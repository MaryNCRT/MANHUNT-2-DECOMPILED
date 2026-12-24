// Menu items of the front end that show a value: text of any item, information about a saved game,
// sliders, the brightness slider with its sample boxes, key bindings and the list of display modes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CD3D9EnumAdapterInfo_t.h"
#include "mh2/classes/CD3D9Enumeration_t.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SaveSlot_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_KeyBinding.h"
#include "mh2/classes/neo_SingleListBox.h"
#include "mh2/classes/neo_Slider.h"
#include "mh2/classes/neo_SliderBrightness.h"
#include "mh2/classes/neo_SlotInfo.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;
typedef int32_t HResult;

// D3DDISPLAYMODE
struct D3D9DisplayMode {
    uint32_t width;
    uint32_t height;
    uint32_t refreshRate;
    int32_t format;
};
MH2_SIZE(D3D9DisplayMode, 0x10);

// DXUT's CGrowableArray.
template <class T> struct GrowableArray {
    T* data;
    int32_t size;
    int32_t maxSize;
};
MH2_SIZE(GrowableArray<D3D9DisplayMode>, 0xC);

enum {
    kActionCount = 54,
    kLanguageRussian = 6,

    kItemTypeText = 1,  // neo_Item type
    kItemTypeKeyBinding = 0x13,  // set by KeyBinding_Ctor

    kSlotNone = -1,
    kSlotUsed = 0,
    kLevelNewGame = -2,  // CLoadSave_GetSlotCurrentLevel
    kLevelCompleted = -1,
    kDifficultyEasy = 0,
    kDifficultyNormal = 1,

    kMouseLeft = 1,
    kMouseRight = 2,
    kSoundMove = 1,

    kSlotTextChars = 64,
    kModeTextChars = 64,
    kFormatX8R8G8B8 = 0x16,  // D3DFMT_X8R8G8B8
    kBoxAlpha = 0x6E,
};

// Byte offsets of the virtual functions used here.
enum {
    ITEM_SET_SELECTED = 0x10,
};

extern "C" {
uint32_t TextStyle_t_GetTextColour_0040FA36();
void* CD3D9Enumeration_t_GetAdapterInfoList_0040E680(CD3D9Enumeration_t* self);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
int32_t IsLeftMouseButtonDown_0048FC10();
CD3D9Enumeration_t* DXUTGetD3D9Enumeration_004AE6E0(bool force);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
void CentredToScreen_0053E0D0(Vec2* point);
float GetFontHeight_0053EC60(word_t font, float scale);
void CharToWide_0053ECB0(wchar16* out, const char* text);
void WideStrCpy_0053ED60(wchar16* out, const wchar16* text);
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference, bool centreVertically);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style, bool scaleForLanguage);
wchar16* BuildLevelTitle_00547510(int32_t level);
int32_t Menu_Left_00548B80();
int32_t Menu_Right_00548C30();
int32_t Menu_Accept_00548DE0();
void Item_DrawSelectionBox_0055C150(const wchar16* text, float x, float y, float scaleX, float scaleY, uint32_t red, uint32_t green,
                                    uint32_t blue, uint32_t alpha, int32_t font, word_t unused);
uint8_t Item_IsSelectable_0055C6C0(neo_Item* self);
float KeyBinding_GetBoxWidth_0055D380(neo_KeyBinding* self);
void Item_Render_00560000(neo_Item* self);
void* SingleListBox_Ctor_00560EE0(neo_SingleListBox* self);
void MenuManager_t_ApplyOptions_005625B0(MenuManager_t* self, bool keepKeyBindings);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
wchar16 ToUpperWide_0056ADF0(wchar16 c);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
wchar16* CText_GetMouseRightText_0056B7B0(CText* self);
wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length);
word_t CLoadSave_GetSlotDifficulty_0056C660(CLoadSave* self, word_t slotIndex);
word_t CLoadSave_GetSlotCurrentLevel_0056C680(CLoadSave* self, word_t slotIndex);
wchar16* CLoadSave_GetSlotDateText_0056C6C0(CLoadSave* self, int32_t slotIndex);
wchar16* CLoadSave_GetSlotTimeText_0056C6D0(CLoadSave* self, int32_t slotIndex);
word_t Mem_Alloc_00580ED0(word_t size);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void CIm_t_DrawTriangle2DScaled_0060A2B0(float x1, float y1, float x2, float y2, float x3, float y3, int32_t red, int32_t green,
                                         int32_t blue, int32_t alpha, void* texture, bool scaled);
void _wassert_00616F0C(const char16_t* expression, const char16_t* file, uint32_t line);
HResult CGrowableArray_t_Add_007A7CF0(GrowableArray<D3D9DisplayMode>* self, const D3D9DisplayMode* value);

extern const char* g_KeyTextKeys_006A6DB4[];    // text key of each scan code's name
extern int32_t g_InputEnabled_006B17C4;         // set to 1 when the frontend is left
extern int32_t g_CurrentFont_0075AD9C;
extern uint32_t g_OldScreenHeight_0075CD38;
extern uint32_t g_OldScreenWidth_0075CD3C;
extern int32_t g_OldRefreshRate_0075CD40;
extern int32_t g_SelectedDisplayMode_0075F0E8;  // index into the resolution list
extern CText g_GlobalText_0075FC9C;
extern Settings_t g_Settings_007604C8;
extern int32_t g_Language_007605DC;
extern int32_t g_ControlLayout_007605E0;
extern CLoadSave g_LoadSave_007605F0;
extern uint8_t* g_SaveSlots_0076B324;  // SaveSlots_t; the slots start at 8
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
extern int32_t g_ActionKeys_0076E1C8[][kActionCount];  // scan code bound to each action, per layout
}
// @abi 0x0040FA36 eax()
// @abi 0x0040E680 eax(ecx)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0048FC10 eax()
// @abi 0x004AE6E0 eax(s0:b)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x0053E0D0 void(s0)
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x0053ECB0 void(s0,s1)
// @abi 0x0053ED60 void(s0,s1)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x00547510 eax(s0)
// @abi 0x00548B80 eax()
// @abi 0x00548C30 eax()
// @abi 0x00548DE0 eax()
// @abi 0x0055C150 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10)
// @abi 0x0055C6C0 al(ecx)
// @abi 0x0055D380 st0(ecx)
// @abi 0x00560000 void(ecx)
// @abi 0x00560EE0 eax(ecx)
// @abi 0x005625B0 void(ecx,s0:b)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x0056ADF0 ax(s0:w)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056B7B0 eax(ecx)
// @abi 0x0056B9A0 eax(s0,s1)
// @abi 0x0056C660 eax(ecx,s0)
// @abi 0x0056C680 eax(ecx,s0)
// @abi 0x0056C6C0 eax(ecx,s0)
// @abi 0x0056C6D0 eax(ecx,s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x0060A2B0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11:b)
// @abi 0x00616F0C void(s0,s1,s2)
// @abi 0x007A7CF0 eax(ecx,s0)

// The headers give a string object's first word only (its text pointer).
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline wchar16* GetText(const char* key) { return CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr); }

// Prints a line in the item's font and size.
static inline void PrintItemText(const neo_Item* item, wchar16* text, float x, float y)
{
    PrintText_00544180(text, x, y, item->scaleX, item->scaleY, 0.0f, item->font, true);
}

// Fills a rectangle with one colour.
static inline void DrawBox(float x, float y, float width, float height, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    CIm_t_DrawSprite_0042041B(x, y, width, height, red, green, blue, alpha, nullptr, false, 0, 0);
}

static inline void PlayMoveSound() { cDMAudio_PlayFrontEndSound_004C5540(kSoundMove, -1.0f); }

static inline Vec2 MousePosition()
{
    Vec2 mouse;
    mouse.x = g_InputState_0076BE7C.mouseX;
    mouse.y = g_InputState_0076BE7C.mouseY;
    CentredToScreen_0053E0D0(&mouse);
    return mouse;
}

static inline bool IsMouseButtonDown()
{
    return g_InputEnabled_006B17C4 != 0 &&
           ((g_MouseButtons_0076BE6C & kMouseLeft) != 0 || (g_MouseButtons_0076BE6C & kMouseRight) != 0);
}

// Scales a colour component; the fraction is cut off.
static inline uint8_t ScaleColour(uint8_t component, float scale) { return (uint8_t)(int32_t)((double)component * scale); }

// Rounds towards zero and keeps the low 32 bits, as the original's conversions do.
static inline int32_t ToInt(double value) { return (int32_t)(int64_t)value; }

// The bounds check of DXUT's CGrowableArray::GetAt.
static inline void CheckIndex(int32_t index, int32_t size)
{
    if (index < 0 || index >= size) {
        _wassert_00616F0C(u"nIndex >= 0 && nIndex < m_nSize", u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
    }
}

// The left and right buttons move the slider by one, within 0 and the maximum.
static inline void MoveSliderWithButtons(neo_Slider* self)
{
    if (Menu_Left_00548B80() != 0) {
        self->value = (float)((double)self->value - 1.0);
        if (self->value < 0.0f) {
            self->value = 0.0f;
        } else {
            PlayMoveSound();
        }
    }
    if (Menu_Right_00548C30() != 0) {
        self->value = (float)((double)self->value + 1.0);
        if (self->maximum < self->value) {
            self->value = self->maximum;
        } else {
            PlayMoveSound();
        }
    }
}

struct Rect {
    float x, y, width, height;
};

// The slider's bar on the screen.
static inline Rect GetSliderBar(const neo_Slider* self)
{
    Vec2 origin;
    origin.x = (float)((double)self->x + self->pageOffsetX);
    origin.y = (float)((double)self->y + self->pageOffsetY);
    float x = (float)((double)self->barX + origin.x);
    float y = (float)((double)self->barY + origin.y + 0.02);
    float width = 0.15f;
    float height = 0.02f;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
    return {x, y, width, height};
}

// Draws what a save slot holds: progress and level, difficulty, date and time.
// @fn 0x0055C6D0 void(ecx)
extern "C" void SlotInfo_Render_0055C6D0(neo_SlotInfo* self)
{
    const float left = 0.55f;
    if (self->slot == kSlotNone || ((const SaveSlot_t*)(g_SaveSlots_0076B324 + 8))[self->slot].status != kSlotUsed) {
        return;
    }
    SetTextColour_0053F490(self->red, self->green, self->blue, self->alpha);

    int32_t level = (int32_t)CLoadSave_GetSlotCurrentLevel_0056C680(&g_LoadSave_007605F0, self->slot);
    bool inProgress = false;
    wchar16* text;
    if (level == kLevelNewGame) {
        text = GetText("NEWGA");
    } else if (level == kLevelCompleted) {
        text = GetText("COMPLT");
    } else {
        text = GetText("INPRO");
        inProgress = true;
    }
    text++;  // leaves out the first character

    float y = self->y;
    if (inProgress) {
        wchar16* title = BuildLevelTitle_00547510(level);
        y = (float)((double)y - 0.02f);
        PrintItemText(self, title, left, y);
        y = (float)((double)y + 0.04f);
    }
    PrintItemText(self, text, left, y);

    y = (float)((double)y + 0.04f);
    int32_t difficulty = (int32_t)CLoadSave_GetSlotDifficulty_0056C660(&g_LoadSave_007605F0, self->slot);
    if (difficulty == kDifficultyEasy) {
        text = GetText("EASYU");
    } else if (difficulty == kDifficultyNormal) {
        text = GetText("NORMALU");
    }
    wchar16 buffer[kSlotTextChars];
    WideStrCpy_0053ED60(buffer, text);
    buffer[0] = ToUpperWide_0056ADF0(buffer[0]);
    PrintItemText(self, buffer, left, y);
    GetTextWidth_00543F30(buffer, self->scaleX, self->font, true);  // the width is not used

    // date, space, time
    y = (float)((double)y + 0.04f);
    wchar16* date = CLoadSave_GetSlotDateText_0056C6C0(&g_LoadSave_007605F0, self->slot);
    PrintItemText(self, date, left, y);
    float x = (float)((double)GetTextWidth_00543F30(date, self->scaleX, self->font, true) + 0.55f);
    CharToWide_0053ECB0(buffer, " ");
    PrintItemText(self, buffer, x, y);
    x = (float)((double)GetTextWidth_00543F30(buffer, self->scaleX, self->font, true) + x);
    wchar16* time = CLoadSave_GetSlotTimeText_0056C6D0(&g_LoadSave_007605F0, self->slot);
    PrintItemText(self, time, x, y);
}

// Moves the slider with the buttons or the mouse; the mouse may miss the bar by a fifth of its size.
// @fn 0x0055DC10 void(ecx)
extern "C" void Slider_Update_0055DC10(neo_Slider* self)
{
    MoveSliderWithButtons(self);
    Rect bar = GetSliderBar(self);
    Vec2 mouse = MousePosition();
    if (!IsMouseButtonDown()) {
        return;
    }
    float oldValue = self->value;
    float marginX = (float)((double)bar.width * 0.2f);
    float marginY = (float)((double)bar.height * 0.2f);
    if (!((double)bar.y - marginY <= mouse.y && mouse.y <= (double)bar.y + bar.height + marginY)) {
        return;
    }
    if ((double)bar.x - marginX <= mouse.x && (double)bar.width + bar.x + marginX >= mouse.x) {
        float fraction = (float)(((double)mouse.x - bar.x) / bar.width);
        if (fraction < 0.0f) {
            fraction = 0.0f;
        } else if (fraction > 1.0f) {
            fraction = 1.0f;
        }
        self->value = (float)ToInt((double)self->maximum * fraction + 0.5);
    }
    if (self->value != oldValue) {
        PlayMoveSound();
    }
    MenuManager_t_ApplyOptions_005625B0(MenuManager_t_GetInstance_00562DF0(), true);
}

// Moves the slider with the buttons or the mouse; accepting opens the next page.
// @fn 0x0055E0A0 void(ecx)
extern "C" void SliderBrightness_Update_0055E0A0(neo_SliderBrightness* self)
{
    MoveSliderWithButtons(self);
    if (Menu_Accept_00548DE0() != 0) {
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->nextPageName), 0);
    }
    Rect bar = GetSliderBar(self);
    Vec2 mouse = MousePosition();
    if (!IsMouseButtonDown()) {
        return;
    }
    float oldValue = self->value;
    if (!(bar.y <= mouse.y && (double)bar.y + bar.height >= mouse.y)) {
        return;
    }
    if (bar.x <= mouse.x && (double)bar.width + bar.x >= mouse.x) {
        self->value = (float)ToInt(((double)mouse.x - bar.x) / bar.width * self->maximum + 0.5);
    }
    if (self->value != oldValue) {
        PlayMoveSound();
    }
}

// Draws the item's text: black in front of a selection box, dimmed if the item cannot be selected
// (texts and key bindings are never dimmed).
// @fn 0x0055ECF0 void(ecx,s0)
extern "C" void Item_DrawText_0055ECF0(neo_Item* self, const Vec2* position)
{
    if (String_t_Equals_005FDA80(AsString(&self->textKey), "")) {
        return;
    }
    wchar16* text = GetText(self->textKey);
    if (self->selected && self->drawSelectionBox) {
        SetTextColour_0053F490(self->red, self->green, self->blue, ScaleColour(self->alpha, self->fade));
        const uint8_t* box = self->selectionBoxColour;
        Item_DrawSelectionBox_0055C150(text, position->x, position->y, self->scaleX, self->scaleY, box[0], box[1], box[2],
                                       ScaleColour(box[3], self->fade), self->font, AT(uint32_t, self, 0x68));
    }
    if (self->selected && self->drawSelectionBox) {
        SetTextColour_0053F490(0, 0, 0, 255);
    } else if (self->selected || Item_IsSelectable_0055C6C0(self) || self->type == kItemTypeText || self->type == kItemTypeKeyBinding) {
        SetTextColour_0053F490(self->red, self->green, self->blue, ScaleColour(self->alpha, self->fade));
    } else {
        SetTextColour_0053F490(ScaleColour(self->red, 0.3f), ScaleColour(self->green, 0.3f), ScaleColour(self->blue, 0.3f),
                               ScaleColour(self->alpha, self->fade));
    }
    PrintItemText(self, text, position->x, position->y);
}

// Goes through the display modes with the buttons, or with the mouse on the arrows beside the box,
// and remembers the current mode so that the player can go back to it.
// @fn 0x0055F340 void(ecx)
extern "C" void SingleListBox_Update_0055F340(neo_SingleListBox* self)
{
    if (Menu_Left_00548B80() != 0) {
        if (g_SelectedDisplayMode_0075F0E8 > 0) {
            g_SelectedDisplayMode_0075F0E8--;
            PlayMoveSound();
        }
    } else if (Menu_Right_00548C30() != 0) {
        if (g_SelectedDisplayMode_0075F0E8 < self->modeCount - 1) {
            g_SelectedDisplayMode_0075F0E8++;
            PlayMoveSound();
        }
    } else {
        Menu_Accept_00548DE0();  // the answer makes no difference
    }

    float boxLeft = (float)((double)self->boxX + self->x + 0.25 + self->pageOffsetX);
    float boxTop = (float)((double)self->boxY + self->y + self->pageOffsetY);
    float height = GetFontHeight_0053EC60(g_CurrentFont_0075AD9C, self->scaleY);
    float width = 0.25f;
    float unusedX = 0.0f;
    float unusedY = 0.0f;
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &width, &height, false, false);
    Vec2 mouse = MousePosition();

    // The top edge leaves out the offsets of the box and the page, unlike the bottom one.
    if ((float)((double)boxLeft - 0.03f) < mouse.x && boxLeft > mouse.x && (double)self->y + 0.005f < mouse.y &&
        (float)((double)height + boxTop - 0.01f) > mouse.y && g_SelectedDisplayMode_0075F0E8 > 0 &&
        IsLeftMouseButtonDown_0048FC10() != 0) {
        g_SelectedDisplayMode_0075F0E8--;
        PlayMoveSound();
    }
    double boxRight = (double)width + boxLeft;
    if ((float)(boxRight + 0.005f) < mouse.x && (float)(boxRight + 0.03f) > mouse.x && (double)self->y + 0.005f < mouse.y &&
        (float)((double)height + boxTop - 0.01f) > mouse.y && g_SelectedDisplayMode_0075F0E8 < self->modeCount - 1 &&
        IsLeftMouseButtonDown_0048FC10() != 0) {
        g_SelectedDisplayMode_0075F0E8++;
        PlayMoveSound();
    }

    g_OldRefreshRate_0075CD40 = g_Settings_007604C8.refreshRate;
    g_OldScreenHeight_0075CD38 = (uint32_t)ToInt(g_Settings_007604C8.screenHeight);
    g_OldScreenWidth_0075CD3C = (uint32_t)ToInt(g_Settings_007604C8.screenWidth);
}

// Draws the item, a box beside it and the name of the bound key centred in the box. The inside of
// the box is lighter while the key is being changed.
// @fn 0x00560090 void(ecx)
extern "C" void KeyBinding_Render_00560090(neo_KeyBinding* self)
{
    Item_Render_00560000(self);
    CText_GetMouseRightText_0056B7B0(&g_GlobalText_0075FC9C);  // the text is not used
    float keyWidth = KeyBinding_GetBoxWidth_0055D380(self);
    float borderX = 0.005f;
    float borderY = 0.005f;
    AdjustRectForAspect_0053F5F0(&borderX, &borderY, &borderX, &borderY, false, false);

    float boxWidth = keyWidth;
    float boxX = (float)((double)self->x + keyWidth + (double)keyWidth * 0.01f + self->pageOffsetX);
    float textY = (float)((double)self->pageOffsetY + self->y);
    float boxHeight = GetFontHeight_0053EC60(g_CurrentFont_0075AD9C, self->scaleY);
    if (g_Language_007605DC == kLanguageRussian) {
        boxWidth = (float)((double)keyWidth * 0.75);
    }

    // While editing, the box ignores the page's offset.
    float boxY = self->editing ? self->y : textY;
    uint8_t insideAlpha = self->editing ? 10 : 100;
    DrawBox(boxX, boxY, boxWidth, boxHeight, self->red, self->green, self->blue, kBoxAlpha);
    DrawBox((float)((double)borderX + boxX), (float)((double)borderY + boxY), (float)((double)boxWidth - (double)borderX * 2.0),
            (float)((double)boxHeight - (double)borderY * 2.0), 0, 0, 0, insideAlpha);

    int32_t key = g_ActionKeys_0076E1C8[g_ControlLayout_007605E0][self->actionIndex];
    wchar16* text = GetText(g_KeyTextKeys_006A6DB4[key]);
    double halfBoxWidth = (double)boxWidth * 0.5;
    float textWidth = GetTextWidth_00543F30(text, self->scaleX, g_CurrentFont_0075AD9C, true);
    float offset = (float)(halfBoxWidth - (double)textWidth * 0.5);
    PrintText_00544180(text, (float)((double)boxX + borderX + offset), textY, self->scaleX, self->scaleY, 0.0f, g_CurrentFont_0075AD9C,
                       true);
}

// Draws the item, a box with the selected display mode and an arrow on each side of it. The arrow
// is fainter if there is nothing further that way.
// @fn 0x00560340 void(ecx)
extern "C" void SingleListBox_Render_00560340(neo_SingleListBox* self)
{
    Item_Render_00560000(self);
    float boxLeft = (float)((double)self->boxX + self->x + 0.25 + self->pageOffsetX);
    float fontHeight = GetFontHeight_0053EC60(g_CurrentFont_0075AD9C, self->scaleY);
    float boxTop = (float)((double)self->boxY + self->y + self->pageOffsetY);
    float leftAlpha = 100.0f;
    float rightAlpha = 100.0f;
    float adjustedX = boxLeft;  // not used afterwards
    float adjustedY = self->y;
    float width = 0.25f;
    float height = fontHeight;
    AdjustRectForAspect_0053F5F0(&adjustedX, &adjustedY, &width, &height, false, false);

    // The box ignores the vertical offsets, the arrows do not.
    DrawBox(boxLeft, self->y, width, height, self->red, self->green, self->blue, kBoxAlpha);
    double insideLeft = (double)boxLeft + 0.005f;
    DrawBox((float)insideLeft, (float)((double)self->y + 0.005f), (float)((double)width - 0.01f), (float)((double)height - 0.01f), 0, 0, 0,
            100);

    if (g_SelectedDisplayMode_0075F0E8 == 0) {
        leftAlpha = 50.0f;
    } else if (g_SelectedDisplayMode_0075F0E8 == self->modeCount - 1) {
        rightAlpha = 50.0f;
    }

    float arrowTop = (float)((double)boxTop + 0.01f);
    float arrowBottom = (float)((double)height + boxTop - 0.01f);
    float arrowMiddle = (float)((double)height * 0.5 + boxTop);
    float arrowBase = (float)((double)boxLeft - 0.005f);
    CIm_t_DrawTriangle2DScaled_0060A2B0((float)((double)boxLeft - 0.03f), arrowMiddle, arrowBase, arrowTop, arrowBase, arrowBottom,
                                        self->red, self->green, self->blue, ToInt(leftAlpha), nullptr, true);
    double boxRight = (double)width + boxLeft;
    arrowBase = (float)(boxRight + 0.005f);
    CIm_t_DrawTriangle2DScaled_0060A2B0((float)(boxRight + 0.03f), arrowMiddle, arrowBase, arrowTop, arrowBase, arrowBottom, self->red,
                                        self->green, self->blue, ToInt(rightAlpha), nullptr, true);

    int32_t index = g_SelectedDisplayMode_0075F0E8;
    CheckIndex(index, self->modeCount);
    D3D9DisplayMode mode = ((const D3D9DisplayMode*)self->modes)[index];
    char modeText[kModeTextChars];
    _snprintf(modeText, kModeTextChars, "%d x %d (%dHz)", mode.width, mode.height, mode.refreshRate);

    // The original passes the vertical scale where the font belongs.
    int32_t font = ToInt(self->scaleY);
    float textWidth = GetTextWidth_00543F30(AsciiToWide_0056B9A0(modeText, kModeTextChars), self->scaleX, font, true);
    float offset = (float)((double)width * 0.5 - (double)textWidth * 0.5);
    PrintText_00544180(AsciiToWide_0056B9A0(modeText, kModeTextChars), (float)(offset + insideLeft), self->y, self->scaleX, self->scaleY,
                       0.0f, g_CurrentFont_0075AD9C, true);
}

// Draws the item and its bar: a frame, a black inside and the filled part. An item that is not
// selected is darker.
// @fn 0x00560710 void(ecx)
extern "C" void Slider_Render_00560710(neo_Slider* self)
{
    Item_Render_00560000(self);
    uint8_t red = self->red;
    uint8_t green = self->green;
    uint8_t blue = self->blue;
    uint8_t alpha = self->alpha;
    if (!self->selected) {
        red = ScaleColour(red, 0.6f);
        green = ScaleColour(green, 0.6f);
        blue = ScaleColour(blue, 0.6f);
    }
    SetTextColour_0053F490(red, green, blue, alpha);

    float unusedX = 0.0f;
    float unusedY = 0.0f;
    float borderX = 0.003f;
    float borderY = 0.003f;
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &borderX, &borderY, false, false);
    Rect bar = GetSliderBar(self);

    DrawBox(bar.x, bar.y, bar.width, bar.height, red, green, blue, 255);
    float insideX = (float)((double)borderX + bar.x);
    float insideY = (float)((double)borderY + bar.y);
    double insideWidth = (double)bar.width - (double)borderX * 2.0;
    float insideHeight = (float)((double)bar.height - (double)borderY * 2.0);
    DrawBox(insideX, insideY, (float)insideWidth, insideHeight, 0, 0, 0, 255);
    float fraction = (float)((double)self->value / self->maximum);
    DrawBox(insideX, insideY, (float)(fraction * insideWidth), insideHeight, red, green, blue, 255);
}

// Draws the slider and two sample boxes: one in the grey the chosen brightness gives, one in a
// fixed grey to compare it with.
// @fn 0x005609E0 void(ecx)
extern "C" void SliderBrightness_Render_005609E0(neo_SliderBrightness* self)
{
    Slider_Render_00560710(self);
    float level = (float)((double)self->value - 5.0);
    if (level < 5.0f) {
        level = (float)((double)level * 0.5 + 2.5);
    }
    float fraction = (float)((double)level / self->maximum);
    int32_t shade = ToInt((double)fraction * 255.0 * 0.3f);
    if (shade < 0) {
        shade = 0;
    }

    float unusedX = 0.0f;
    float unusedY = 0.0f;
    float borderX = 0.01f;
    float borderY = 0.01f;
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &borderX, &borderY, false, false);
    float width = self->sampleBoxSize;
    float height = self->sampleBoxSize;
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &width, &height, false, false);

    // The two boxes touch, without a border between them.
    float x = (float)((double)self->sampleBoxX + self->pageOffsetX);
    float y = (float)((double)self->sampleBoxY + self->pageOffsetY);
    DrawBox(x, y, width, height, 0, 0, 0, 255);
    CIm_t_DrawSprite_0042041B((float)((double)borderX + x), (float)((double)borderY + y), (float)((double)width - borderX),
                              (float)((double)height - ((double)borderY + borderY)), shade, shade, shade, 255, nullptr, false, 0, 0);

    width = AT(float, self, 0xAC);  // size of the second box
    height = AT(float, self, 0xAC);
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &width, &height, false, false);
    x = (float)((double)width + x);
    DrawBox(x, y, width, height, 0, 0, 0, 255);
    DrawBox(x, (float)((double)borderY + y), (float)((double)width - borderX), (float)((double)height - ((double)borderY + borderY)), 0x78,
            0x78, 0x78, 255);
}

// Makes the list of the display modes of the first graphics card (32-bit colour only) and selects
// the current one.
// @fn 0x00560F20 eax(s0,s1,s2,s3)
extern "C" neo_SingleListBox* SingleListBox_Create_00560F20(const String_t* name, const Vec2* position, const String_t* unused,
                                                           const Vec2* boxPosition)
{
    (void)unused;
    neo_SingleListBox* item = (neo_SingleListBox*)Mem_Alloc_00580ED0(0x8C);
    if (item != nullptr) {
        item = (neo_SingleListBox*)SingleListBox_Ctor_00560EE0(item);
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    AT(uint32_t, &item->red, 0) = TextStyle_t_GetTextColour_0040FA36();
    String_t_AssignString_005FDD40(AsString(&item->textKey), name);
    item->x = position->x;
    item->y = position->y;
    item->boxX = boxPosition->x;
    item->boxY = boxPosition->y;
    item->selectable = true;
    CallThis<void>(VFUNC(item, ITEM_SET_SELECTED), item, (int32_t) false);
    g_SelectedDisplayMode_0075F0E8 = 0;

    CD3D9Enumeration_t* enumeration = DXUTGetD3D9Enumeration_004AE6E0(false);
    typedef GrowableArray<CD3D9EnumAdapterInfo_t*> AdapterList;
    typedef GrowableArray<D3D9DisplayMode> ModeList;
    for (int32_t i = 0;; i++) {
        const AdapterList* adapters = (const AdapterList*)CD3D9Enumeration_t_GetAdapterInfoList_0040E680(enumeration);
        CheckIndex(0, adapters->size);
        // The last mode is left out.
        if (i >= ((const ModeList*)adapters->data[0]->DisplayModeList)->size - 1) {
            break;
        }
        adapters = (const AdapterList*)CD3D9Enumeration_t_GetAdapterInfoList_0040E680(enumeration);
        CheckIndex(0, adapters->size);
        const ModeList* modes = (const ModeList*)adapters->data[0]->DisplayModeList;
        CheckIndex(i, modes->size);
        D3D9DisplayMode mode = modes->data[i];
        if (mode.format == kFormatX8R8G8B8) {
            CGrowableArray_t_Add_007A7CF0((ModeList*)&item->modes, &mode);
        }
    }

    for (int32_t i = 0; i < item->modeCount; i++) {
        CheckIndex(i, item->modeCount);
        D3D9DisplayMode mode = ((const D3D9DisplayMode*)item->modes)[i];
        if ((double)mode.width == g_Settings_007604C8.screenWidth && (double)mode.height == g_Settings_007604C8.screenHeight &&
            (int32_t)mode.refreshRate == g_Settings_007604C8.refreshRate) {
            g_SelectedDisplayMode_0075F0E8 = i;
            break;
        }
    }
    return item;
}
