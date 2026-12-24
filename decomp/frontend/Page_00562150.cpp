// The menu system: MenuManager_t (list of pages, named options, colour ramp flashes) and
// neo::Page (a grid of 25 rows by 5 columns of menu items, with one item selected).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MenuOption_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_SaveGamesPage.h"

extern "C" {
float RandomFloat_00401040();
int32_t SaveProfile_t_GetWidescreen_00404BFC();
int32_t GetFrontendMode_004103A7();
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
bool CIniFileHandler_ReadKey_0053B190(void* self, String_t* key);
void ApplyControlScheme_0053F2E0(bool keepKeyBindings);
void TexAnimator_SetEnabled_00554FD0(TexAnimator* self, bool enabled);
void HudManager_t_ApplyDifficultyLayout_0055A2F0(HudManager_t* self);
bool Item_IsSelectable_0055C6C0(neo_Item* self);
void MenuOption_t_SetValue_00561AF0(MenuOption_t* self, word_t value);
void* MenuManager_t_Ctor_00561B00(MenuManager_t* self);
void MenuManager_t_AddPage_005626A0(MenuManager_t* self, neo_Page* page);
void Page_Render_005640C0(neo_Page* self);
bool Page_IsIngame_00564200(neo_Page* self);
void Page_EnlargeIngameText_00564510(neo_Page* self);
void Page_AddItem_005646F0(neo_Page* self, neo_Item* item);
void Page_SelectDifficultyItem_00564820(neo_Page* self);
void SceneSelectionPage_CreateDefaultList_00566C20(neo_Page* self);
neo_Page* SceneSelectionPage_Ctor_00566F60(void* memory);
void* Mem_Alloc_00580ED0(int32_t size);
void Mem_Free_00580EF0(void* memory);
void SetGameViewWindow_005C3A70();
void SetFullViewWindow_005C3B30();
void CDecals_t_RemoveAll_005E43C0();
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void* String_t_String_t_005FDDF0(String_t* self, int32_t capacity);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
void CColourRamp_t_SetBlend_00605C00(float blend);
void CColourRamp_t_FlashRamp_00605E20(const char* name, int32_t rampId, float secondsIn, float secondsOn, float secondsOut);
void CColourRamp_t_Update_00606270();
void StaticDtorMenuManager_00636890();

// Defined further down.
void Page_RefreshItems_00565D60(neo_Page* self);
void Page_Dtor_00563AF0(neo_Page* self);
void Page_ApplyItems_00563B80(neo_Page* self);
String_t* Page_GetName_00426B91(neo_Page* self);

extern uint8_t vt_neo_Page_00665BE4[];
extern uint32_t g_GameTimeMs_006ECE6C;
extern bool g_SaveOperationActive_0075F0F2;    // set by the LoadGame item when it requests a load
extern bool g_DeleteOperationActive_0075F0F8;  // set by the DeleteGame item when it requests a delete
extern MenuManager_t g_MenuManager_0075F110;
extern uint32_t g_MenuManagerInitialised_0075F6DC;  // bit 0
extern String_t g_BrightnessSliderName_0075F6E8;
extern bool g_LanguageItemLocked_0079E704;
}
// @abi 0x00401040 st0()
// @abi 0x00404BFC eax()
// @abi 0x004103A7 eax()
// @abi 0x0041CD6C eax()
// @abi 0x004C5540 void(s0,s1)
// @abi 0x0053B190 al(ecx,s0)
// @abi 0x0053F2E0 void(s0:b)
// @abi 0x00554FD0 void(ecx,s0:b)
// @abi 0x0055A2F0 void(ecx)
// @abi 0x0055C6C0 al(ecx)
// @abi 0x00561AF0 void(ecx,s0)
// @abi 0x00561B00 eax(ecx)
// @abi 0x005626A0 void(ecx,s0)
// @abi 0x005640C0 void(ecx)
// @abi 0x00564200 al(ecx)
// @abi 0x00564510 void(ecx)
// @abi 0x005646F0 void(ecx,s0)
// @abi 0x00564820 void(ecx)
// @abi 0x00566C20 void(ecx)
// @abi 0x00566F60 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005C3A70 void()
// @abi 0x005C3B30 void()
// @abi 0x005E43C0 void()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDC70 void(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x005FDDF0 eax(ecx,s0)
// @abi 0x005FDE20 eax(ecx,s0)
// @abi 0x00605C00 void(s0)
// @abi 0x00605E20 void(s0,s1,s2,s3,s4)
// @abi 0x00606270 void()

enum {
    PAGE_ROWS = 25,
    PAGE_COLUMNS = 5,
    MENU_OPTION_COUNT = 50,
};

// Byte offsets of the virtual functions used here.
enum {
    PAGE_SET_MANAGER = 0x0C,
    PAGE_ACTIVATE = 0x30,
    PAGE_ALIGN_ITEMS = 0x3C,
    PAGE_PARSE_ITEM = 0x44,

    ITEM_DELETE = 0x00,
    ITEM_UPDATE_UNSELECTED = 0x08,
    ITEM_SET_SELECTED = 0x10,
    ITEM_APPLY = 0x14,
    ITEM_REFRESH = 0x18,
    ITEM_ALIGN = 0x28,
};

// The headers give a string object's first word only (its text pointer).
static inline String_t* PageName(neo_Page* page) { return (String_t*)&page->name; }
static inline String_t* ItemName(neo_Item* item) { return (String_t*)&item->name; }

static inline MenuOption_t* Options(MenuManager_t* self) { return &AT(MenuOption_t, self, 0xF8); }

static inline neo_Item*& ItemAt(neo_Page* self, uint32_t row, uint32_t column)
{
    return ((neo_Item**)self->items)[row * PAGE_COLUMNS + column];
}

static inline neo_Item* SelectedItem(neo_Page* self)
{
    return ItemAt(self, self->selectedRow, self->selectedColumn);
}

// Counts down to the next colour ramp flash of the front end (not in the in-game menu). When the
// timer runs out a random number decides whether to flash now.
// Original quirk: it subtracts the whole game time in seconds, not the time since the last frame.
// @fn 0x00562150 void(ecx)
extern "C" void MenuManager_t_UpdateColourRamp_00562150(MenuManager_t* self)
{
    neo_Page* page = (neo_Page*)self->currentPage;
    if (page == nullptr || Page_IsIngame_00564200(page)) {
        return;
    }
    float seconds = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
    float timer = (float)((double)self->colourRampTimer - seconds);
    self->colourRampTimer = timer;
    if (timer < 0.0f) {
        float chance = (float)((double)RandomFloat_00401040() * 100.0);
        if (self->colourRampFrequency > chance) {
            self->colourRampTimer = (float)((double)self->colourRampSecondsOn + self->colourRampSecondsIn + self->colourRampSecondsOut);
            CColourRamp_t_FlashRamp_00605E20(self->colourRampName, self->colourRampId, self->colourRampSecondsIn,
                                             self->colourRampSecondsOn, self->colourRampSecondsOut);
        }
    }
}

// Opens a page without making it the current one.
// @fn 0x00562250 void(ecx,s0,s1,s2:b)
extern "C" void MenuManager_t_OpenPageNoHistory_00562250(MenuManager_t* self, int32_t pageIndex, int32_t transition, uint8_t openMode)
{
    neo_Page* page = (neo_Page*)self->pages[pageIndex];
    CallThis<void>(VFUNC(page, PAGE_SET_MANAGER), page, self);
    Page_RefreshItems_00565D60(page);
    void* activate = VFUNC(page, PAGE_ACTIVATE);
    page->openMode = openMode;
    CallThis<void>(activate, page, true, transition);
}

// Makes a page the current one, remembers the one before it, and activates it.
// @fn 0x00562290 void(ecx,s0,s1,s2:b)
extern "C" void MenuManager_t_OpenPage_00562290(MenuManager_t* self, int32_t pageIndex, int32_t transition, uint8_t openMode)
{
    self->previousPage = self->currentPage;
    neo_Page* page = (neo_Page*)self->pages[pageIndex];
    self->currentPage = page;
    CallThis<void>(VFUNC(page, PAGE_SET_MANAGER), page, self);
    Page_RefreshItems_00565D60((neo_Page*)self->currentPage);
    ((neo_Page*)self->currentPage)->openMode = openMode;
    page = (neo_Page*)self->currentPage;
    CallThis<void>(VFUNC(page, PAGE_ACTIVATE), page, true, transition);
}

// True if the current page has this name.
// @fn 0x005623F0 al(ecx,s0)
extern "C" bool MenuManager_t_IsCurrentPage_005623F0(MenuManager_t* self, const String_t* name)
{
    neo_Page* page = (neo_Page*)self->currentPage;
    return page != nullptr && String_t_Equals_005FDA80(PageName(page), name->text);
}

// True if the current page's name starts with this text.
// @fn 0x00562420 al(ecx,s0)
extern "C" bool MenuManager_t_CurrentPageStartsWith_00562420(MenuManager_t* self, const String_t* prefix)
{
    neo_Page* page = (neo_Page*)self->currentPage;
    if (page == nullptr) {
        return false;
    }
    String_t start;
    String_t_String_t_005FDE20(&start, PageName(page));
    String_t_Truncate_005FDC70(&start, prefix->length);
    bool equal = String_t_Equals_005FDA80(&start, prefix->text);
    String_t_Dtor_005FDB40(&start);
    return equal;
}

// True if the page before the current one has this name.
// @fn 0x00562480 al(ecx,s0)
extern "C" bool MenuManager_t_IsPreviousPage_00562480(MenuManager_t* self, const String_t* name)
{
    neo_Page* page = (neo_Page*)self->previousPage;
    return page != nullptr && String_t_Equals_005FDA80(PageName(page), name->text);
}

// Finds a page by name; null if there is none. The page list ends with a null.
// @fn 0x005624B0 eax(ecx,s0)
extern "C" neo_Page* MenuManager_t_FindPage_005624B0(MenuManager_t* self, const String_t* name)
{
    for (int32_t i = 0; self->pages[i] != nullptr; i++) {
        if (String_t_Equals_005FDA80(PageName((neo_Page*)self->pages[i]), name->text)) {
            return (neo_Page*)self->pages[i];
        }
    }
    return nullptr;
}

// Current value of a named option, 0 if there is no such option.
// @fn 0x00562510 eax(ecx,s0)
extern "C" int32_t MenuManager_t_GetOptionValue_00562510(MenuManager_t* self, const String_t* name)
{
    MenuOption_t* options = Options(self);
    for (int32_t i = 0; i < MENU_OPTION_COUNT; i++) {
        if (String_t_Equals_005FDA80((String_t*)&options[i].name, name->text)) {
            return *(int32_t*)options[i].value;
        }
    }
    return 0;
}

// Highest value of a named option, 0 if there is no such option.
// @fn 0x00562560 eax(ecx,s0)
extern "C" int32_t MenuManager_t_GetOptionMax_00562560(MenuManager_t* self, const String_t* name)
{
    MenuOption_t* options = Options(self);
    for (int32_t i = 0; i < MENU_OPTION_COUNT; i++) {
        if (String_t_Equals_005FDA80((String_t*)&options[i].name, name->text)) {
            return options[i].maximum;
        }
    }
    return 0;
}

// Puts the option values into effect: brightness, view window, HUD layout and controls.
// @fn 0x005625B0 void(ecx,s0:b)
extern "C" void MenuManager_t_ApplyOptions_005625B0(MenuManager_t* self, bool keepKeyBindings)
{
    int32_t brightness = MenuManager_t_GetOptionValue_00562510(self, &g_BrightnessSliderName_0075F6E8);
    CColourRamp_t_SetBlend_00605C00((float)(brightness / 20.0));
    CColourRamp_t_Update_00606270();
    if (SaveProfile_t_GetWidescreen_00404BFC() == 0) {
        SetGameViewWindow_005C3A70();
    }
    if (SaveProfile_t_GetWidescreen_00404BFC() == 1) {
        SetFullViewWindow_005C3B30();
    }
    if (GetFrontendMode_004103A7() == 2) {
        CDecals_t_RemoveAll_005E43C0();
        HudManager_t_ApplyDifficultyLayout_0055A2F0(HudManager_t_GetInstance_0041CD6C());
    }
    ApplyControlScheme_0053F2E0(keepKeyBindings);
}

// Changes a named option; does nothing if there is no such option.
// @fn 0x00562630 void(ecx,s0,s1)
extern "C" void MenuManager_t_SetOptionValue_00562630(MenuManager_t* self, const String_t* name, word_t value)
{
    MenuOption_t* options = Options(self);
    for (int32_t i = 0; i < MENU_OPTION_COUNT; i++) {
        if (String_t_Equals_005FDA80((String_t*)&options[i].name, name->text)) {
            MenuOption_t_SetValue_00561AF0(&options[i], value);
            return;
        }
    }
}

// Turns the menu on or off. Turning it off forgets the open pages.
// @fn 0x00562680 void(ecx,s0:b)
extern "C" void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active)
{
    self->active = active;
    if (!active) {
        self->previousPage = nullptr;
        self->currentPage = nullptr;
    }
}

// Creates and adds the scene selection page that needs no menu file.
// @fn 0x005626E0 void(ecx)
extern "C" void MenuManager_t_CreateSceneSelectionPage_005626E0(MenuManager_t* self)
{
    void* memory = Mem_Alloc_00580ED0(0x10A0);
    // Original bug: a failed allocation is used as if it had worked.
    neo_Page* page = memory != nullptr ? SceneSelectionPage_Ctor_00566F60(memory) : nullptr;
    CStrId_t_SetString_005FDD60(PageName(page), "DefPageSel_0");
    CStrId_t_SetString_005FDD60((String_t*)&page->parentName, "main");
    SceneSelectionPage_CreateDefaultList_00566C20(page);
    MenuManager_t_AddPage_005626A0(self, page);
}

// Shows or hides the four animated noise layers.
// @fn 0x00562A80 void(ecx,s0:b)
extern "C" void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled)
{
    void** layers = &self->noiseLayer0;
    for (int32_t i = 0; i < 4; i++) {
        if (layers[i] != nullptr) {
            TexAnimator_SetEnabled_00554FD0((TexAnimator*)layers[i], enabled);
        }
    }
}

// Lays out the items of every page again.
// @fn 0x00562AB0 void(ecx)
extern "C" void MenuManager_t_RealignPages_00562AB0(MenuManager_t* self)
{
    for (void** page = self->pages; *page != nullptr; page++) {
        CallThis<void>(VFUNC(*page, PAGE_ALIGN_ITEMS), *page);
    }
}

// Destroys a page and frees its memory if bit 0 of the flags is set.
// @fn 0x00562AE0 eax(ecx,s0:b)
extern "C" neo_Page* Page_ScalarDeletingDtor_00562AE0(neo_Page* self, uint8_t flags)
{
    Page_Dtor_00563AF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The one menu manager, constructed on first use.
// @fn 0x00562DF0 eax()
extern "C" MenuManager_t* MenuManager_t_GetInstance_00562DF0()
{
    if ((g_MenuManagerInitialised_0075F6DC & 1) == 0) {
        g_MenuManagerInitialised_0075F6DC |= 1;
        MenuManager_t_Ctor_00561B00(&g_MenuManager_0075F110);
        atexit(StaticDtorMenuManager_00636890);
    }
    return &g_MenuManager_0075F110;
}

// Applies the items of the current page. The brightness and new game pages also put the
// options into effect.
// @fn 0x00562F00 void(ecx)
extern "C" void MenuManager_t_ApplyCurrentPage_00562F00(MenuManager_t* self)
{
    Page_ApplyItems_00563B80((neo_Page*)self->currentPage);
    if (String_t_Equals_005FDA80(Page_GetName_00426B91((neo_Page*)self->currentPage), "ingame brightness") ||
        String_t_Equals_005FDA80(Page_GetName_00426B91((neo_Page*)self->currentPage), "brightness") ||
        String_t_Equals_005FDA80(Page_GetName_00426B91((neo_Page*)self->currentPage), "new game")) {
        MenuManager_t_ApplyOptions_005625B0(self, true);
    }
}

// Constructs an empty page.
// @fn 0x00563A10 eax(ecx)
extern "C" neo_Page* Page_Ctor_00563A10(neo_Page* self)
{
    String_t* backgroundTextureName = (String_t*)&self->backgroundTextureName;
    self->vtable = (void**)vt_neo_Page_00665BE4;
    String_t_String_t_005FDA60(backgroundTextureName);
    self->backgroundX = 0.0f;
    self->backgroundY = 0.0f;
    self->backgroundWidth = 0.0f;
    self->backgroundHeight = 0.0f;
    String_t_String_t_005FDA60((String_t*)&self->parentName);
    String_t_String_t_005FDA60(PageName(self));
    String_t* hints = (String_t*)self->buttonHints;
    for (int32_t i = 0; i < 4; i++) {
        String_t_String_t_005FDA60(&hints[i]);
    }
    AT(float, self, 0x26C) = 0.0f;
    AT(float, self, 0x270) = 0.0f;
    CStrId_t_SetString_005FDD60(backgroundTextureName, "");

    self->backgroundAnim = 0;
    self->openMode = 1;
    AT(uint8_t, self, 0x15) = 1;
    self->selectedRow = 0;
    self->selectedColumn = 0;
    self->selectionChanged = false;
    self->active = false;
    self->manager = nullptr;
    self->targetPage = 0;
    self->transition = 0;
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        self->items[i] = nullptr;
    }
    self->itemAlignX = 0.0f;
    self->itemAlign = 3;
    self->buttonHintCount = 0;
    self->pageType = 0;
    return self;
}

// Deletes all items and the page's strings.
// @fn 0x00563AF0 void(ecx)
extern "C" void Page_Dtor_00563AF0(neo_Page* self)
{
    self->vtable = (void**)vt_neo_Page_00665BE4;
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        void* item = self->items[i];
        if (item != nullptr) {
            CallThis<void*>(VFUNC(item, ITEM_DELETE), item, 1);
        }
        self->items[i] = nullptr;
    }
    String_t* hints = (String_t*)self->buttonHints;
    for (int32_t i = 3; i >= 0; i--) {
        String_t_Dtor_005FDB40(&hints[i]);
    }
    String_t_Dtor_005FDB40(PageName(self));
    String_t_Dtor_005FDB40((String_t*)&self->parentName);
    String_t_Dtor_005FDB40((String_t*)&self->backgroundTextureName);
}

// Lets every item put its setting into effect.
// @fn 0x00563B80 void(ecx)
extern "C" void Page_ApplyItems_00563B80(neo_Page* self)
{
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        void* item = self->items[i];
        if (item != nullptr) {
            CallThis<void>(VFUNC(item, ITEM_APPLY), item);
        }
    }
}

// Puts an item into the first free row of a column; drops it if the column is full.
// @fn 0x00563BC0 void(ecx,s0,s1)
extern "C" void Page_AddItemToColumn_00563BC0(neo_Page* self, neo_Item* item, int32_t column)
{
    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        if (ItemAt(self, row, column) == nullptr) {
            ItemAt(self, row, column) = item;
            return;
        }
    }
}

// Puts an item into the first free column of a row; drops it if the row is full.
// @fn 0x00563C00 void(ecx,s0,s1)
extern "C" void Page_AddItemToRow_00563C00(neo_Page* self, neo_Item* item, int32_t row)
{
    for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
        if (ItemAt(self, row, column) == nullptr) {
            ItemAt(self, row, column) = item;
            return;
        }
    }
}

// Notes a moved selection and plays the menu sound for it.
static inline void SelectionMoved(neo_Page* self, neo_Item* previous)
{
    if (SelectedItem(self) != previous) {
        self->selectionChanged = true;
        cDMAudio_PlayFrontEndSound_004C5540(0, -1.0f);
    }
}

// Moves the selection down to the next selectable item of the column, wrapping around.
// @fn 0x00563C40 void(ecx)
extern "C" void Page_SelectNextRow_00563C40(neo_Page* self)
{
    neo_Item* previous = SelectedItem(self);
    do {
        self->selectedRow++;
        if (self->selectedRow == PAGE_ROWS) {
            self->selectedRow = 0;
        }
    } while (SelectedItem(self) == nullptr || !Item_IsSelectable_0055C6C0(SelectedItem(self)));
    SelectionMoved(self, previous);
}

// Moves the selection up to the next selectable item of the column, wrapping around.
// @fn 0x00563CE0 void(ecx)
extern "C" void Page_SelectPreviousRow_00563CE0(neo_Page* self)
{
    neo_Item* previous = SelectedItem(self);
    do {
        if (self->selectedRow == 0) {
            self->selectedRow = PAGE_ROWS - 1;
        } else {
            self->selectedRow--;
        }
    } while (SelectedItem(self) == nullptr || !Item_IsSelectable_0055C6C0(SelectedItem(self)));
    SelectionMoved(self, previous);
}

// Moves the selection left to the next selectable item of the row, wrapping around.
// @fn 0x00563D80 void(ecx)
extern "C" void Page_SelectPreviousColumn_00563D80(neo_Page* self)
{
    neo_Item* previous = SelectedItem(self);
    do {
        if (self->selectedColumn == 0) {
            self->selectedColumn = PAGE_COLUMNS - 1;
        } else {
            self->selectedColumn--;
        }
    } while (SelectedItem(self) == nullptr || !Item_IsSelectable_0055C6C0(SelectedItem(self)));
    SelectionMoved(self, previous);
}

// Moves the selection right to the next selectable item of the row, wrapping around.
// @fn 0x00563E20 void(ecx)
extern "C" void Page_SelectNextColumn_00563E20(neo_Page* self)
{
    neo_Item* previous = SelectedItem(self);
    do {
        self->selectedColumn++;
        if (self->selectedColumn == PAGE_COLUMNS) {
            self->selectedColumn = 0;
        }
    } while (SelectedItem(self) == nullptr || !Item_IsSelectable_0055C6C0(SelectedItem(self)));
    SelectionMoved(self, previous);
}

// Selects the first selectable item, row by row.
// @fn 0x00563FD0 void(ecx)
extern "C" void Page_SelectFirstItem_00563FD0(neo_Page* self)
{
    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr && Item_IsSelectable_0055C6C0(item)) {
                self->selectedRow = row;
                self->selectedColumn = column;
                item = ItemAt(self, row, column);
                CallThis<void>(VFUNC(item, ITEM_SET_SELECTED), item, true);
                return;
            }
        }
    }
}

// Finds an item by name; null if there is none.
// @fn 0x00564040 eax(ecx,s0)
extern "C" neo_Item* Page_FindItem_00564040(neo_Page* self, const String_t* name)
{
    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr && String_t_Equals_005FDA80(ItemName(item), name->text)) {
                return ItemAt(self, row, column);
            }
        }
    }
    return nullptr;
}

// The page's name.
// @fn 0x00426B91 eax(ecx)
extern "C" String_t* Page_GetName_00426B91(neo_Page* self)
{
    return PageName(self);
}

// Updates the items outside the selected row. A row whose first column is empty is left out.
// @fn 0x00564260 void(ecx)
extern "C" void Page_UpdateUnselectedItems_00564260(neo_Page* self)
{
    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
            if (row != self->selectedRow && ItemAt(self, row, 0) != nullptr && ItemAt(self, row, column) != nullptr) {
                neo_Item* item = ItemAt(self, row, column);
                CallThis<void>(VFUNC(item, ITEM_UPDATE_UNSELECTED), item);
            }
        }
    }
}

// Selects the item at a position, if there is one, and deselects all others.
// @fn 0x005642C0 void(ecx,s0,s1)
extern "C" void Page_SetSelection_005642C0(neo_Page* self, uint32_t row, uint32_t column)
{
    self->selectedRow = row;
    self->selectedColumn = column;
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        void* item = self->items[i];
        if (item != nullptr) {
            CallThis<void>(VFUNC(item, ITEM_SET_SELECTED), item, false);
        }
    }
    neo_Item* selected = SelectedItem(self);
    if (selected != nullptr) {
        CallThis<void>(VFUNC(selected, ITEM_SET_SELECTED), selected, true);
    }
}

// Aligns one item the way the page asks for.
// @fn 0x005644C0 void(ecx,s0)
extern "C" void Page_AlignItem_005644C0(neo_Page* self, neo_Item* item)
{
    bool ingame = String_t_Find_005FDBB0(PageName(self), "ingame") != nullptr;
    CallThis<void>(VFUNC(item, ITEM_ALIGN), item, self->itemAlignX, self->itemAlign, ingame);
}

// Finds the row and column of a named item. If there is none it leaves both untouched and only
// formats an error message that goes nowhere.
// @fn 0x005645D0 void(ecx,s0,s1,s2)
extern "C" void Page_FindItemPosition_005645D0(neo_Page* self, const String_t* name, uint32_t* rowOut, uint32_t* columnOut)
{
    for (uint32_t row = 0; row < PAGE_ROWS; row++) {
        for (uint32_t column = 0; column < PAGE_COLUMNS; column++) {
            neo_Item* item = ItemAt(self, row, column);
            if (item != nullptr && String_t_Equals_005FDA80(ItemName(item), name->text)) {
                *rowOut = row;
                *columnOut = column;
                return;
            }
        }
    }
    char message[256];
    sprintf(message, "Could not find item: %s", name->text);
}

// Aligns all items of the page.
// @fn 0x005646B0 void(ecx)
extern "C" void Page_AlignItems_005646B0(neo_Page* self)
{
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        neo_Item* item = (neo_Item*)self->items[i];
        if (item != nullptr) {
            Page_AlignItem_005644C0(self, item);
        }
    }
}

// Selects an item by name.
// @fn 0x005647E0 void(ecx,s0)
extern "C" void Page_SelectItemByName_005647E0(neo_Page* self, const String_t* name)
{
    // Original bug: a name that is not found leaves these unset. What the original then uses are
    // the words that happened to be in their stack slots, the two pointers below.
    uint32_t row = (uint32_t)(uintptr_t)name;
    uint32_t column = (uint32_t)(uintptr_t)self;
    Page_FindItemPosition_005645D0(self, name, &row, &column);
    self->selectedColumn = column;
    self->selectedRow = row;
    Page_SetSelection_005642C0(self, row, column);
}

// Reads one item from the menu file and adds it to the page. The language item is thrown away
// when the language may not be changed. Returns the item, or null.
// @fn 0x00565D00 eax(ecx,s0,s1)
extern "C" neo_Item* Page_AddParsedItem_00565D00(neo_Page* self, String_t* key, void* iniFile)
{
    neo_Item* item = CallThis<neo_Item*>(VFUNC(self, PAGE_PARSE_ITEM), self, key, iniFile);
    if (item == nullptr) {
        return nullptr;
    }
    if (g_LanguageItemLocked_0079E704 && String_t_Find_005FDBB0(ItemName(item), "language") != nullptr) {
        CallThis<void*>(VFUNC(item, ITEM_DELETE), item, 1);
        return nullptr;
    }
    Page_AddItem_005646F0(self, item);
    return item;
}

// Lets every item read its value again.
// @fn 0x00565D60 void(ecx)
extern "C" void Page_RefreshItems_00565D60(neo_Page* self)
{
    Page_SelectDifficultyItem_00564820(self);
    for (int32_t i = 0; i < PAGE_ROWS * PAGE_COLUMNS; i++) {
        void* item = self->items[i];
        if (item != nullptr) {
            CallThis<void>(VFUNC(item, ITEM_REFRESH), item);
        }
    }
}

// Reads the page's items from the menu file up to the end mark, then selects the first one.
// @fn 0x00565DA0 void(ecx,s0)
extern "C" void Page_LoadPage_00565DA0(neo_Page* self, void* iniFile)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 256);
    while (CIniFileHandler_ReadKey_0053B190(iniFile, &key)) {
        Page_AddParsedItem_00565D00(self, &key, iniFile);
    }
    Page_EnlargeIngameText_00564510(self);
    Page_SelectFirstItem_00563FD0(self);
    String_t_Dtor_005FDB40(&key);
}

// Draws the saved games page, except while a saved game is being loaded or deleted.
// @fn 0x005664A0 void(ecx)
extern "C" void SaveGamesPage_Render_005664A0(neo_SaveGamesPage* self)
{
    if (!g_SaveOperationActive_0075F0F2 && !g_DeleteOperationActive_0075F0F8) {
        Page_Render_005640C0((neo_Page*)self);
    }
}
