// Menu items of the front end, second part: the switch (a row of choices), the factories the menu
// file parser uses for each kind of item, item and page destructors, commands, and the
// constructor of the menu manager.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CLoadSave.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/DisplayMode_t.h"
#include "mh2/classes/FlexTextPart_t.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MenuOption_t.h"
#include "mh2/classes/Settings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_ControllerSetup.h"
#include "mh2/classes/neo_DefaultSettingsPage.h"
#include "mh2/classes/neo_InfoPage.h"
#include "mh2/classes/neo_IngameBrightnessPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_LevelNameFlexText.h"
#include "mh2/classes/neo_LinkToPage.h"
#include "mh2/classes/neo_LoadGame.h"
#include "mh2/classes/neo_MenuKeyboard.h"
#include "mh2/classes/neo_NewGameBrightnessPage.h"
#include "mh2/classes/neo_SingleListBox.h"
#include "mh2/classes/neo_SliderBrightness.h"
#include "mh2/classes/neo_SlotInfo.h"
#include "mh2/classes/neo_StartLanguageSelectionPage.h"
#include "mh2/classes/neo_StartLink.h"
#include "mh2/classes/neo_Switch.h"
#include "mh2/classes/neo_Text.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

enum {
    kActionCount = 54,
    kMenuOptionCount = 50,
    kItemsPerRow = 5,
    kLevelKeyChars = 12,

    // neo_Item type
    kItemTypeText = 1,
    kItemTypeSlotInfo = 2,
    kItemTypeCommand = 4,
    kItemTypeLink = 8,
    kItemTypeMenuKeyboard = 0x10,

    // flags of the deleting destructors
    kDeleteFree = 1,
    kDeleteArray = 2,

    kLoadSaveState3B = 0x3B,  // (?) failed or cancelled
    kSaveRequest9 = 9,        // (?) made by the MenuKeyboard item
    kSoundAccept = 2,
    kMouseLeft = 1,
    kInputButton4 = 4,        // (?) a new press of it holds back the closing of the pause menu
};

// Byte offsets of the virtual functions used here.
enum {
    ITEM_DELETE = 0x00,
    ITEM_UPDATE = 0x04,
    ITEM_RENDER = 0x0C,
    ITEM_APPLY = 0x14,
    ITEM_REFRESH = 0x18,
    ITEM_GET_WIDTH = 0x20,
};

extern "C" {
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
bool GetLevelTextKeys_00547320(int32_t level, char* numberKey, char* nameKey, int32_t keySize);
int32_t Menu_Accept_00548DE0();
void LayeredPage_Dtor_005519E0(LayeredPage* self);
void FlexText_AddKeyPart_00558670(neo_FlexText* self, CText* textSource, const char* key);
wchar16* FlexText_GetPartText_005587B0(neo_FlexText* self, const FlexTextPart_t* part, wchar16* buffer, int32_t capacity);
void FlexText_Render_00558E80(neo_FlexText* self);
void TextStyle_t_SetTextColour_0055BD90(word_t colour);
uint32_t TextStyle_t_GetTextColour_0040FA36();
void* Item_Ctor_0055C040(void* memory);
void Item_DrawPicture_0055C3E0(neo_Item* self, const Vec2* position);
bool Item_WasClicked_0055C660(neo_Item* self);
void Command_Execute_0055CC60(neo_Item* item, String_t* command);
void* Switch_Ctor_0055E2B0(void* memory);
void Switch_CreateChoices_0055E7F0(neo_Switch* self, int32_t count, const Vec2* positions, const String_t* textKeys, int32_t selected);
void Item_DrawText_0055ECF0(neo_Item* self, const Vec2* position);
void Command_ExecuteWithArgument_0055F1A0(neo_Item* item, String_t* command);
void SingleListBox_Dtor_00561130(neo_SingleListBox* self);
void* LevelNameFlexText_Ctor_00561190(void* memory);
void* LoadingBar_t_Ctor_00561300(LoadingBar_t* self);
void* MenuOption_t_Ctor_00561A90(MenuOption_t* self);
void MenuManager_t_GoBack_005622E0(MenuManager_t* self);
int32_t MenuManager_t_GetOptionValue_00562510(MenuManager_t* self, const String_t* name);
void MenuManager_t_SetOptionValue_00562630(MenuManager_t* self, const String_t* name, word_t value);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, const String_t* name, int32_t openMode);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void Page_Dtor_00563AF0(neo_Page* self);
void Item_Dtor_005666A0(neo_Item* self);
wchar16 ToUpperWide_0056ADF0(wchar16 c);
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
word_t ClosePauseMenu_005C4590();
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
int32_t String_t_IndexOf_005FDB80(String_t* self, char c);
char* String_t_Find_005FDBB0(String_t* self, const char* what);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void _wassert_00616F0C(const wchar16* message, const wchar16* file, uint32_t line);
void Sub_00636860();

// Defined further down.
void Item_Render_00560000(neo_Item* self);
void Command_Dispatch_00560050(neo_Item* item, String_t* command);

extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_neo_Text_00664A70[];
extern uint8_t vt_neo_SaveAndRun_00664F54[];
extern uint8_t vt_neo_Switch_006651C0[];
extern uint8_t vt_neo_SlotInfo_00665218[];
extern uint8_t vt_neo_Command_00665248[];
extern uint8_t vt_neo_LoadGame_00665278[];
extern uint8_t vt_neo_LinkToPage_00665308[];
extern uint8_t vt_neo_StartLink_00665338[];
extern uint8_t vt_neo_SliderBrightness_00665368[];
extern uint8_t vt_neo_ControllerSetup_00665398[];
extern uint8_t vt_neo_MenuKeyboard_006653CC[];
extern uint8_t vt_neo_IngameBrightnessPage_00665634[];
extern uint8_t vt_neo_NewGameBrightnessPage_00665684[];
extern uint8_t vt_neo_StartLanguageSelectionPage_006656D4[];
extern uint8_t vt_neo_DefaultSettingsPage_00665724[];

extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_DefaultKeys0_006D03A8[][kActionCount];  // default keys of each "controltype" choice
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_SelectedDisplayMode_0075F0E8;  // index into the resolution list
extern LoadingBar_t g_LoadingBar_0075F0FC;
extern uint32_t g_LoadingBarInit_0075F10C;  // bit 0: constructed
extern CText g_GlobalText_0075FC9C;
extern Settings_t g_Settings_007604C8;
extern CLoadSave g_LoadSave_007605F0;
extern int32_t g_SaveRequest_0076B304;
extern uint32_t g_MouseButtons_0076BE6C;
extern InputState_t g_InputState_0076BE7C;
}
// @abi 0x004C5540 void(s0,s1)
// @abi 0x00547320 al(s0,s1,s2,s3)
// @abi 0x00548DE0 eax()
// @abi 0x005519E0 void(ecx)
// @abi 0x00558670 void(ecx,s0,s1)
// @abi 0x005587B0 eax(ecx,s0,s1,s2)
// @abi 0x00558E80 void(ecx)
// @abi 0x0055BD90 void(s0)
// @abi 0x0040FA36 eax()
// @abi 0x0055C040 eax(ecx)
// @abi 0x0055C3E0 void(ecx,s0)
// @abi 0x0055C660 al(ecx)
// @abi 0x0055CC60 void(s0,s1)
// @abi 0x0055E2B0 eax(ecx)
// @abi 0x0055E7F0 void(ecx,s0,s1,s2,s3)
// @abi 0x0055ECF0 void(ecx,s0)
// @abi 0x0055F1A0 void(s0,s1)
// @abi 0x00561130 void(ecx)
// @abi 0x00561190 eax(ecx)
// @abi 0x00561300 eax(ecx)
// @abi 0x00561A90 eax(ecx)
// @abi 0x005622E0 void(ecx)
// @abi 0x00562510 eax(ecx,s0)
// @abi 0x00562630 void(ecx,s0,s1)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x00563AF0 void(ecx)
// @abi 0x005666A0 void(ecx)
// @abi 0x0056ADF0 ax(s0:w)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005C4590 eax()
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDB80 eax(ecx,s0:b)
// @abi 0x005FDBB0 eax(ecx,s0)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDD60 eax(ecx,s0)
// @abi 0x00616F0C void(s0,s1,s2)

// The headers give a string object's first word only (its text pointer).
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline neo_Item* Choices(neo_Switch* self) { return (neo_Item*)self->choices; }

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

// Makes the default keys of a control type the current ones.
static inline void CopyControlTypeBindings(const neo_Switch* self)
{
    for (int32_t action = 0; action < kActionCount; action++) {
        g_Settings_007604C8.keyBindings[action] = g_DefaultKeys0_006D03A8[self->selectedIndex][action];
    }
}

// Destroys the switch and its choices.
// @fn 0x0055E2F0 void(ecx)
extern "C" void Switch_Dtor_0055E2F0(neo_Switch* self)
{
    self->vtable = (void**)vt_neo_Switch_006651C0;
    neo_Item* choices = Choices(self);
    if (choices != nullptr) {
        // delete[]: the number of elements is stored in front of the array
        int32_t* header = (int32_t*)choices - 1;
        if (*header == 0) {
            Mem_Free_00580EF0(header);
        } else {
            CallThis<void>(VFUNC(choices, ITEM_DELETE), choices, (int32_t)(kDeleteFree | kDeleteArray));
        }
    }
    DestroyItem(self);
}

// Stores the selected choice in the option the switch is named after. "controltype" also
// replaces the key bindings.
// @fn 0x0055E4A0 void(ecx)
extern "C" void Switch_Apply_0055E4A0(neo_Switch* self)
{
    String_t* name = AsString(&self->name);
    int32_t selected = self->selectedIndex;
    MenuManager_t_SetOptionValue_00562630(MenuManager_t_GetInstance_00562DF0(), name, selected);
    if (String_t_Equals_005FDA80(name, "controltype")) {
        CopyControlTypeBindings(self);
    }
}

// Selects the choice the option currently has, the first one if its value is out of range.
// @fn 0x0055E580 void(ecx)
extern "C" void Switch_Refresh_0055E580(neo_Switch* self)
{
    int32_t value = MenuManager_t_GetOptionValue_00562510(MenuManager_t_GetInstance_00562DF0(), AsString(&self->name));
    self->selectedIndex = value;
    self->savedIndex = value;
    if (value < 0 || value >= self->choiceCount) {
        self->selectedIndex = 0;
    }
    for (int32_t i = 0; i < self->choiceCount; i++) {
        Choices(self)[i].selected = false;
    }
    Choices(self)[self->selectedIndex].selected = true;
}

// Goes back to the choice the last refresh found, and applies it.
// @fn 0x0055E5F0 void(ecx)
extern "C" void Switch_Restore_0055E5F0(neo_Switch* self)
{
    self->selectedIndex = self->savedIndex;
    CallThis<void>(VFUNC(self, ITEM_APPLY), self);
}

// Distance from the switch's own position to the right end of its last choice.
// @fn 0x0055E610 st0(ecx,s0)
extern "C" float Switch_GetWidth_0055E610(neo_Switch* self, word_t unused)
{
    neo_Item* last = &Choices(self)[self->choiceCount - 1];
    float lastWidth = CallThis<float>(VFUNC(last, ITEM_GET_WIDTH), last, unused);
    last = &Choices(self)[self->choiceCount - 1];
    return (float)((double)last->x - self->x + lastWidth);
}

// Moves the switch; the choices keep their distance to it.
// @fn 0x0055E660 void(ecx,s0)
extern "C" void Switch_SetX_0055E660(neo_Switch* self, float x)
{
    // new float[choiceCount], which asks for the largest size if the multiplication overflows
    uint64_t size = (uint64_t)(uint32_t)self->choiceCount * 4;
    float* offsets = (float*)Mem_Alloc_00580ED0((size >> 32) != 0 ? 0xFFFFFFFFu : (uint32_t)size);
    for (int32_t i = 0; i < self->choiceCount; i++) {
        offsets[i] = Choices(self)[i].x - self->x;
    }
    self->x = x;
    for (int32_t i = 0; i < self->choiceCount; i++) {
        Choices(self)[i].x = offsets[i] + self->x;
    }
    Mem_Free_00580EF0(offsets);
}

// Called when another choice is selected. "controltype" takes effect at once.
// @fn 0x0055E6F0 void(ecx)
extern "C" void Switch_OnChange_0055E6F0(neo_Switch* self)
{
    String_t* name = AsString(&self->name);
    self->changed = true;
    if (String_t_Equals_005FDA80(name, "controltype")) {
        int32_t selected = self->selectedIndex;
        MenuManager_t_SetOptionValue_00562630(MenuManager_t_GetInstance_00562DF0(), name, selected);
        g_Settings_007604C8.controlType = 1 - self->selectedIndex;
        CopyControlTypeBindings(self);
    }
}

// Destroys one item, or with bit 1 of the flags an array of them; bit 0 also frees the memory.
// @fn 0x0055E940 eax(ecx,s0:b)
extern "C" void* Item_VectorDeletingDtor_0055E940(neo_Item* self, uint8_t flags)
{
    if (flags & kDeleteArray) {
        int32_t* header = (int32_t*)self - 1;  // number of elements
        for (int32_t i = *header - 1; i >= 0; i--) {
            DestroyItem(&self[i]);
        }
        if (flags & kDeleteFree) {
            Mem_Free_00580EF0(header);
        }
        return header;
    }
    DestroyItem(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The first update makes a request to the save system. The next one goes to the following page,
// or back if the request ended in state 3B.
// @fn 0x0055E9E0 void(ecx)
extern "C" void MenuKeyboard_Update_0055E9E0(neo_MenuKeyboard* self)
{
    if (AT(uint8_t, &self->requested, 0) != 1) {
        g_SaveRequest_0076B304 = kSaveRequest9;
        self->requested = true;
        return;
    }
    self->requested = false;
    if (g_LoadSave_007605F0.state == kLoadSaveState3B) {
        MenuManager_t_GoBack_005622E0(MenuManager_t_GetInstance_00562DF0());
        return;
    }
    MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->nextPageName), 1);
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055EA30 eax(ecx,s0:b)
extern "C" neo_Command* Command_ScalarDeletingDtor_0055EA30(neo_Command* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_Command_00665248;
    String_t_Dtor_005FDB40(AsString(&self->targetPageName));
    DestroyItem(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055EAD0 eax(ecx,s0:b)
extern "C" neo_LoadGame* LoadGame_ScalarDeletingDtor_0055EAD0(neo_LoadGame* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_LoadGame_00665278;
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x8C));
    self->vtable = (void**)vt_neo_SaveAndRun_00664F54;
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x84));
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x7C));
    DestroyItem(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055EBA0 eax(ecx,s0:b)
extern "C" neo_SliderBrightness* SliderBrightness_ScalarDeletingDtor_0055EBA0(neo_SliderBrightness* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_SliderBrightness_00665368;
    String_t_Dtor_005FDB40(AsString(&self->nextPageName));
    Item_Dtor_005666A0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055EBE0 eax(ecx,s0:b)
extern "C" neo_ControllerSetup* ControllerSetup_ScalarDeletingDtor_0055EBE0(neo_ControllerSetup* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_ControllerSetup_00665398;
    Switch_Dtor_0055E2F0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055EC10 eax(ecx,s0:b)
extern "C" neo_MenuKeyboard* MenuKeyboard_ScalarDeletingDtor_0055EC10(neo_MenuKeyboard* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_MenuKeyboard_006653CC;
    String_t_Dtor_005FDB40(AsString(&self->nextPageName));
    DestroyItem(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The factories below do not survive a failed allocation, as in the original.

// Makes a plain text item whose name is also the key of its text.
// @fn 0x0055EFF0 eax(s0,s1,s2)
extern "C" neo_Text* Text_Create_0055EFF0(const String_t* name, const Vec2* position, const Vec2* scale)
{
    neo_Text* item = (neo_Text*)Mem_Alloc_00580ED0(0x78);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_Text_00664A70;
        item->type = kItemTypeText;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), name);
    SetPosition(item, position);
    SetScaleIfGiven(item, scale);
    SetStyleColour(item);
    item->selectable = false;
    return item;
}

// Makes the item that describes a save slot. It is always called "SLOTINFO"; the name from the
// menu file is not used.
// @fn 0x0055F080 eax(s0,s1,s2,s3)
extern "C" neo_SlotInfo* SlotInfo_Create_0055F080(const String_t* name, const Vec2* position, const Vec2* scale, float a4)
{
    (void)name;
    neo_SlotInfo* item = (neo_SlotInfo*)Mem_Alloc_00580ED0(0x80);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        AT(float, item, 0x7C) = 0.1f;
        item->vtable = (void**)vt_neo_SlotInfo_00665218;
        item->slot = 0;
        item->type = kItemTypeSlotInfo;
    }
    CStrId_t_SetString_005FDD60(AsString(&item->name), "SLOTINFO");
    item->slot = -1;
    SetPosition(item, position);
    uint32_t colour = TextStyle_t_GetTextColour_0040FA36();
    AT(float, item, 0x7C) = a4;
    AT(uint32_t, &item->red, 0) = colour;
    SetScaleIfGiven(item, scale);
    item->selectable = false;
    return item;
}

// Makes an item that runs the command it is named after.
// @fn 0x0055F120 eax(s0,s1,s2,s3)
extern "C" neo_Command* Command_Create_0055F120(const String_t* name, const Vec2* position, const String_t* textKey,
                                                const String_t* targetPageName)
{
    neo_Command* item = (neo_Command*)Mem_Alloc_00580ED0(0x84);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_Command_00665248;
        String_t_String_t_005FDA60(AsString(&item->targetPageName));
        item->type = kItemTypeCommand;
        item->resumePending = false;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    SetStyleColour(item);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    String_t_AssignString_005FDD40(AsString(&item->targetPageName), targetPageName);
    return item;
}

// Selects a display mode in the resolution list; nothing changes if the list does not have it.
// @fn 0x0055F5F0 void(ecx,s0,s1,s2)
extern "C" void SingleListBox_SelectMode_0055F5F0(neo_SingleListBox* self, int32_t height, int32_t width, int32_t refreshRate)
{
    for (int32_t i = 0; i < self->modeCount; i++) {
        // the bounds check of DXUT's CGrowableArray::GetAt
        if (i < 0 || i >= self->modeCount) {
            _wassert_00616F0C((const wchar16*)u"nIndex >= 0 && nIndex < m_nSize",
                              (const wchar16*)u"w:\\manhunt2_pc\\mh2_vs2005\\dxut\\core\\DXUTmisc.h", 0x58);
        }
        const DisplayMode_t* mode = &((const DisplayMode_t*)self->modes)[i];
        if (mode->width == width && mode->height == height && mode->refreshRate == refreshRate) {
            g_SelectedDisplayMode_0075F0E8 = i;
            return;
        }
    }
}

// Makes an item that opens the page it is named after.
// @fn 0x0055FB20 eax(s0,s1,s2,s3:b)
extern "C" neo_LinkToPage* LinkToPage_Create_0055FB20(const String_t* name, const String_t* textKey, const Vec2* position, bool openMode)
{
    neo_LinkToPage* item = (neo_LinkToPage*)Mem_Alloc_00580ED0(0x7C);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_LinkToPage_00665308;
        item->type = kItemTypeLink;
        item->openMode = true;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    SetStyleColour(item);
    item->openMode = openMode;
    return item;
}

// Makes the page link of the start page, which has no selection box.
// @fn 0x0055FC00 eax(s0,s1,s2,s3:b)
extern "C" neo_StartLink* StartLink_Create_0055FC00(const String_t* name, const String_t* textKey, const Vec2* position, bool openMode)
{
    neo_StartLink* item = (neo_StartLink*)Mem_Alloc_00580ED0(0x80);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->type = kItemTypeLink;
        item->openMode = true;
        item->vtable = (void**)vt_neo_StartLink_00665338;
    }
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    SetStyleColour(item);
    item->openMode = openMode;
    item->drawSelectionBox = false;
    return item;
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x0055FD60 eax(ecx,s0:b)
extern "C" neo_Switch* Switch_ScalarDeletingDtor_0055FD60(neo_Switch* self, uint8_t flags)
{
    Switch_Dtor_0055E2F0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes a switch with its choices (their positions are relative to it) and selects the one the
// option has.
// @fn 0x0055FD80 eax(s0,s1,s2,s3,s4,s5,s6)
extern "C" neo_Switch* Switch_Create_0055FD80(const String_t* name, const String_t* textKey, const Vec2* position, int32_t choiceCount,
                                              const Vec2* choicePositions, const String_t* choiceTextKeys, int32_t selected)
{
    void* memory = (void*)Mem_Alloc_00580ED0(0x8C);
    neo_Switch* item = memory != nullptr ? (neo_Switch*)Switch_Ctor_0055E2B0(memory) : nullptr;
    String_t_AssignString_005FDD40(AsString(&item->name), name);
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    SetPosition(item, position);
    SetStyleColour(item);
    Switch_CreateChoices_0055E7F0(item, choiceCount, choicePositions, choiceTextKeys, selected);
    CallThis<void>(VFUNC(item, ITEM_REFRESH), item);
    return item;
}

// @fn 0x0055FFA0 eax(s0,s1)
extern "C" neo_MenuKeyboard* MenuKeyboard_Create_0055FFA0(const String_t* textKey, const String_t* nextPageName)
{
    neo_MenuKeyboard* item = (neo_MenuKeyboard*)Mem_Alloc_00580ED0(0x84);
    if (item != nullptr) {
        Item_Ctor_0055C040(item);
        item->vtable = (void**)vt_neo_MenuKeyboard_006653CC;
        String_t_String_t_005FDA60(AsString(&item->nextPageName));
        item->type = kItemTypeMenuKeyboard;
        item->requested = false;
    }
    String_t_AssignString_005FDD40(AsString(&item->textKey), textKey);
    String_t_AssignString_005FDD40(AsString(&item->nextPageName), nextPageName);
    return item;
}

// Runs a menu command, such as "resume" or "load level (name)".
// @fn 0x00560050 void(s0,s1)
extern "C" void Command_Dispatch_00560050(neo_Item* item, String_t* command)
{
    if (String_t_IndexOf_005FDB80(command, '(') == -1) {
        Command_Execute_0055CC60(item, command);
    } else {
        Command_ExecuteWithArgument_0055F1A0(item, command);
    }
}

// Draws the item's picture, then its text, both moved by the page's offset.
// @fn 0x00560000 void(ecx)
extern "C" void Item_Render_00560000(neo_Item* self)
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
}

// @fn 0x00560C70 void(ecx)
extern "C" void Switch_Render_00560C70(neo_Switch* self)
{
    Item_Render_00560000(self);
    for (int32_t i = 0; i < self->choiceCount; i++) {
        neo_Item* choice = &Choices(self)[i];
        choice->pageOffsetX = self->pageOffsetX;
        choice->pageOffsetY = self->pageOffsetY;
        CallThis<void>(VFUNC(choice, ITEM_RENDER), choice);
    }
}

// Runs the command when the item is accepted or clicked. A pending resume closes the pause menu
// once the button is no longer newly pressed, so that the game does not see the press.
// @fn 0x00560E50 void(ecx)
extern "C" void Command_Update_00560E50(neo_Command* self)
{
    if (Menu_Accept_00548DE0() != 0 || Item_WasClicked_0055C660(self)) {
        Command_Dispatch_00560050(self, AsString(&self->name));
        if (g_InputEnabled_006B17C4 != 0 && (g_MouseButtons_0076BE6C & kMouseLeft) != 0) {
            cDMAudio_PlayFrontEndSound_004C5540(kSoundAccept, -1.0f);
        }
    }
    if (self->resumePending) {
        bool newlyPressed = g_InputEnabled_006B17C4 != 0 && (g_InputState_0076BE7C.heldButtons & kInputButton4) == 0 &&
                            (g_InputState_0076BE7C.buttons & kInputButton4) != 0;
        if (!newlyPressed) {
            ClosePauseMenu_005C4590();
            self->resumePending = false;
        }
    }
}

// Destroys the item; bit 0 of the flags also frees its memory.
// @fn 0x00561170 eax(ecx,s0:b)
extern "C" neo_SingleListBox* SingleListBox_ScalarDeletingDtor_00561170(neo_SingleListBox* self, uint8_t flags)
{
    SingleListBox_Dtor_00561130(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes the text box that shows the name of the current level.
// @fn 0x005611B0 eax(s0,s1,s2)
extern "C" neo_LevelNameFlexText* LevelNameFlexText_Create_005611B0(const Vec2* position, const Vec2* boxSize, const Vec2* scale)
{
    void* memory = (void*)Mem_Alloc_00580ED0(0x1E8);
    neo_LevelNameFlexText* item = memory != nullptr ? (neo_LevelNameFlexText*)LevelNameFlexText_Ctor_00561190(memory) : nullptr;
    SetPosition(item, position);
    item->boxWidth = boxSize->x;
    item->boxHeight = boxSize->y;
    SetScaleIfGiven(item, scale);
    SetStyleColour(item);
    item->selectable = false;
    return item;
}

// The text of a part in capitals and with spaces for underscores. What stands between two '~'
// is a control word and stays as it is.
// @fn 0x00561230 eax(ecx,s0,s1,s2)
extern "C" wchar16* LevelNameFlexText_GetPartText_00561230(neo_LevelNameFlexText* self, const FlexTextPart_t* part, wchar16* buffer,
                                                           int32_t capacity)
{
    FlexText_GetPartText_005587B0(self, part, buffer, capacity);
    bool inControlWord = false;
    for (int32_t i = 0; i < capacity && buffer[i] != 0; i++) {
        if (buffer[i] == '~') {
            inControlWord = !inControlWord;
        } else if (!inControlWord) {
            buffer[i] = buffer[i] == '_' ? (wchar16)' ' : ToUpperWide_0056ADF0(buffer[i]);
        }
    }
    return buffer;
}

// Sets the text to the current level's (the first of its two text keys) and draws it.
// @fn 0x005612A0 void(ecx)
extern "C" void LevelNameFlexText_Render_005612A0(neo_LevelNameFlexText* self)
{
    char numberKey[kLevelKeyChars];
    char nameKey[kLevelKeyChars];
    GetLevelTextKeys_00547320(g_LevelNumber_006ECBA0, numberKey, nameKey, kLevelKeyChars);
    self->partCount = 0;
    FlexText_AddKeyPart_00558670(self, &g_GlobalText_0075FC9C, numberKey);
    FlexText_Render_00558E80(self);
}

// The colours of the loading screen, constructed on first use.
// @fn 0x0042E162 eax()
extern "C" LoadingBar_t* LoadingBar_t_GetInstance_0042E162()
{
    if ((g_LoadingBarInit_0075F10C & 1) == 0) {
        g_LoadingBarInit_0075F10C |= 1;
        LoadingBar_t_Ctor_00561300(&g_LoadingBar_0075F0FC);
        atexit(Sub_00636860);
    }
    return &g_LoadingBar_0075F0FC;
}

// @fn 0x00561910 void(s0:b,s1:b,s2:b,s3:b)
extern "C" void TextStyle_t_SetTextColourRGBA_00561910(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    uint32_t colour = red | (uint32_t)green << 8 | (uint32_t)blue << 16 | (uint32_t)alpha << 24;
    TextStyle_t_SetTextColour_0055BD90(colour);
}

// Updates the selected item, if there is one.
// @fn 0x00564220 void(ecx)
extern "C" void InfoPage_UpdateSelected_00564220(neo_InfoPage* self)
{
    void* item = self->items[self->selectedRow * kItemsPerRow + self->selectedColumn];
    if (item != nullptr) {
        CallThis<void>(VFUNC(item, ITEM_UPDATE), item);
    }
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00561970 eax(ecx,s0:b)
extern "C" neo_IngameBrightnessPage* IngameBrightnessPage_ScalarDeletingDtor_00561970(neo_IngameBrightnessPage* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_IngameBrightnessPage_00665634;
    Page_Dtor_00563AF0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x005619C0 eax(ecx,s0:b)
extern "C" neo_NewGameBrightnessPage* NewGameBrightnessPage_ScalarDeletingDtor_005619C0(neo_NewGameBrightnessPage* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_NewGameBrightnessPage_00665684;
    Page_Dtor_00563AF0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00561A10 eax(ecx,s0:b)
extern "C" neo_StartLanguageSelectionPage* StartLanguageSelectionPage_ScalarDeletingDtor_00561A10(neo_StartLanguageSelectionPage* self,
                                                                                                 uint8_t flags)
{
    self->vtable = (void**)vt_neo_StartLanguageSelectionPage_006656D4;
    Page_Dtor_00563AF0(self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00561A60 eax(ecx,s0:b)
extern "C" neo_DefaultSettingsPage* DefaultSettingsPage_ScalarDeletingDtor_00561A60(neo_DefaultSettingsPage* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_DefaultSettingsPage_00665724;
    LayeredPage_Dtor_005519E0((LayeredPage*)self);
    if (flags & kDeleteFree) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00561B00 eax(ecx)
extern "C" MenuManager_t* MenuManager_t_Ctor_00561B00(MenuManager_t* self)
{
    self->loaded = false;
    AT(int32_t, self, 0x4) = 0;
    self->currentPage = nullptr;
    self->previousPage = nullptr;
    self->pageCount = 0;
    self->active = true;
    MenuOption_t* options = &AT(MenuOption_t, self, 0xF8);
    for (int32_t i = 0; i < kMenuOptionCount; i++) {
        MenuOption_t_Ctor_00561A90(&options[i]);
    }
    String_t_String_t_005FDA60(AsString(&self->colourRampName));
    // colourRampTimer is left as it is
    self->colourRampSecondsIn = 0.0f;
    self->colourRampSecondsOn = 0.0f;
    self->colourRampSecondsOut = 0.0f;
    self->colourRampFrequency = 0.0f;
    self->noiseLayer0 = nullptr;
    self->noiseLayer1 = nullptr;
    self->noiseLayer2 = nullptr;
    self->noiseLayer3 = nullptr;
    self->backgroundAnim = nullptr;
    self->layoutLanguage = 0;
    return self;
}

// Is a page of the in-game (pause) menu open?
// @fn 0x00561BE0 al(ecx)
extern "C" bool MenuManager_t_IsIngamePage_00561BE0(MenuManager_t* self)
{
    neo_Page* page = (neo_Page*)self->currentPage;
    return page != nullptr && String_t_Find_005FDBB0(AsString(&page->name), "ingame") != nullptr;
}
