// Full-screen system messages (controller, disc, quit, new game), the layered menu backgrounds
// with their TV inset, the "confirm new game" page and the layered page's transitions and effects.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/ConfirmNewGamePage.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/EyeLayerInset.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/LayeredBackground.h"
#include "mh2/classes/LayeredBackgroundManager_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/RandomOverlay.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/TvLayerInset.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_Picture.h"

typedef uint16_t wchar16;

// One of the three scrolling layers of a LayeredBackground, from +0x80.
struct BackgroundLayer {
    String_t textureName;
    uint8_t unk_8[0x38];
    void* texture;
};
MH2_SIZE(BackgroundLayer, 0x44);

extern "C" {
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);

float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
char* CText_GetTextAscii_0056B6F0(CText* self, const char* key, int32_t* outDuration);
wchar16* AsciiToWide_0056B9A0(const char* text, int32_t length);
void CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs);
void CTextOverlay_Update_0058A3D0(CTextOverlay* self, int32_t timeStepMs, int32_t playSound);
void CTextOverlay_Render_0058ACB0(CTextOverlay* self);
void DrawFullScreenRect_00549FC0(int32_t red, int32_t green, int32_t blue, int32_t alpha);

void MessageBox_Open2_00547780(const wchar16* text, const wchar16* title, const wchar16* button1, const wchar16* button2,
                               int32_t selected, int32_t confirmButton, bool a7);
void MessageBox_UpdateAndDraw_00549EE0();
int32_t SetMessageScreen_00549490(int32_t screen);
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
void imp_PostQuitMessage(int32_t exitCode);

MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, String_t* name, int32_t openMode);
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
void ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t* self, bool newGameAfter);

void Page_Dtor_00563AF0(neo_Page* self);
void Page_Render_005640C0(neo_Page* self);
void Page_Update_00565E10(neo_Page* self);
int32_t Page_ParseItem_00564E80(neo_Page* self, String_t* token, CIniFileHandler* file);
void ConfirmNewGamePage_Dtor_00550590(ConfirmNewGamePage* self);
void CIniFileHandler_ReadQuotedString_0053BF40(CIniFileHandler* self, String_t* string);

void* TvLayerInset_Ctor_00550220(TvLayerInset* self);
EyeLayerInset* EyeLayerInset_Ctor_0053D590(EyeLayerInset* self);
neo_Picture* Picture_Create_0055CA50(String_t* textureName, const Vec2* position, const Vec2* size);
void* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);
void LayeredBackground_Ctor_00550E60(LayeredBackground* self);
void StaticDtorLayeredBackgroundManager_006366C0();
void KeyFrameAnim_t_Dtor_00554A50(KeyFrameAnim_t* self);
void RandomOverlay_Dtor_00553A00(RandomOverlay* self);

void DrawItemAt_005534B0(Vec2* offset, float fade, neo_Item* item);
void DrawItemAlphaGhost_005534E0(Vec2* offset, neo_Item* item);
void DrawItemBoldGhost_00553550(Vec2* offset, neo_Item* item);
void DrawItemWarped_005535C0(Vec2* offset, neo_Item* item);

extern CText g_GlobalText_0075FC9C;
extern CTextOverlay g_SystemOverlay_006C6BB8;       // controller, disc and save messages
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageBoxSelected_0075C974;
extern int32_t g_MessageBoxConfirmButton_0075C978;  // choosing this one gives result 1
extern int32_t g_MessageBoxResult_0075CAC8;         // -1 none yet, 1 confirmed, 0 another button
extern SaveProfile_t* g_SaveProfile_007604B0;
extern float g_FrameTime_006ECE68;
extern TextureManager_t g_TextureManager_0075BDB8;
extern LayeredBackgroundManager_t g_LayeredBackgrounds_0075E490;
extern uint32_t g_LayeredBackgroundsInit_0075EE3C;  // bit 0: constructed

// Switches that turn off drawing of one kind of item effect.
extern bool g_HideNormalItems_0075EE45;
extern bool g_HideAlphaGhostItems_0075EE46;
extern bool g_HideBoldGhostItems_0075EE47;
extern bool g_HideWarpedItems_0075EE48;

extern uint8_t g_TransitionsCreated_0075EE4B;
extern KeyFrameAnim_t g_SlideOutPositive_0075EE4C;  // the four page transitions
extern KeyFrameAnim_t g_SlideInNegative_0075EE64;
extern KeyFrameAnim_t g_SlideInPositive_0075EE7C;
extern KeyFrameAnim_t g_SlideOutNegative_0075EE94;

extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_TvLayerInset_0066449C[];
extern uint8_t vt_LayeredBackground_00664524[];
extern uint8_t vt_LayeredPage_00664674[];
}

// @abi 0x00580ED0 eax(s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0056B6F0 eax(ecx,s0,s1)
// @abi 0x0056B9A0 eax(s0,s1)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
// @abi 0x0058B2B0 void(ecx,s0,s1,s2)
// @abi 0x0058A3D0 void(ecx,s0,s1)
// @abi 0x0058ACB0 void(ecx)
// @abi 0x00549FC0 void(s0,s1,s2,s3)
// @abi 0x00547780 void(s0,s1,s2,s3,s4,s5,s6:b)
// @abi 0x00549EE0 void()
// @abi 0x00549490 eax(s0)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x00562DF0 eax()
// @abi 0x00562680 void(ecx,s0:b)
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00594D60 eax()
// @abi 0x00594730 void(ecx,s0:b)
// @abi 0x00563AF0 void(ecx)
// @abi 0x005640C0 void(ecx)
// @abi 0x00565E10 void(ecx)
// @abi 0x00564E80 eax(ecx,s0,s1)
// @abi 0x0053BF40 void(ecx,s0)
// @abi 0x0053D590 eax(ecx)
// @abi 0x0055CA50 eax(s0,s1,s2)
// @abi 0x00569630 eax(ecx,s0)
// @abi 0x00550E60 void(ecx)
// @abi 0x006366C0 void()
// @abi 0x00554A50 void(ecx)
// @abi 0x00553A00 void(ecx)
// @abi 0x005534B0 void(s0,s1,s2)
// @abi 0x005534E0 void(s0,s1)
// @abi 0x00553550 void(s0,s1)
// @abi 0x005535C0 void(s0,s1)

// The class headers show a string object as its first field, the text pointer.
static inline String_t* AsString(char** text)
{
    return (String_t*)text;
}

static inline LayeredBackground* BackgroundAt(LayeredBackgroundManager_t* manager, int32_t index)
{
    return (LayeredBackground*)(manager->backgrounds + index * 0x19C);
}

// Shows a text on the system overlay, over whatever is on screen.
static inline void ShowOnSystemOverlay(const wchar16* text)
{
    CTextOverlay_SetText_0058B2B0(&g_SystemOverlay_006C6BB8, text, 0, -1);
    CTextOverlay_Update_0058A3D0(&g_SystemOverlay_006C6BB8, -1, 1);
    CTextOverlay_Render_0058ACB0(&g_SystemOverlay_006C6BB8);
}

// Black screen with one text from the global text file.
static inline void DrawSystemMessage(const char* textKey)
{
    DrawFullScreenRect_00549FC0(0, 0, 0, 255);
    ShowOnSystemOverlay(CText_GetText_0056B730(&g_GlobalText_0075FC9C, textKey, nullptr));
}

// Returns the x at which the text is centred on the screen.
// @fn 0x0054A050 st0(s0,s1,s2)
extern "C" float CentreTextX_0054A050(const wchar16* text, float scale, int32_t font)
{
    double width = GetTextWidth_00543F30(text, scale, font, false);
    return (float)(0.5 - width * 0.5);
}

// Returns the x at which the text ends at rightX.
// @fn 0x0054A080 st0(s0,s1,s2,s3)
extern "C" float RightAlignText8X_0054A080(const char* text, float rightX, float scale, int32_t font)
{
    double width = GetTextWidth8_005440E0(text, scale, font, false);
    return (float)((double)rightX - width);
}

// "Quit the game?": yes ends the program, no closes the message.
// @fn 0x0054A0C0 void()
extern "C" void UpdateQuitGameScreen_0054A0C0()
{
    const wchar16* no = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "NO", nullptr);
    const wchar16* yes = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "YES", nullptr);
    const wchar16* question = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "QUITC_PC", nullptr);
    MessageBox_Open2_00547780(question, nullptr, yes, no, 2, 1, false);
    if (g_MessageBoxResult_0075CAC8 == 1) {
        g_MessageBoxSelected_0075C974 = g_MessageBoxConfirmButton_0075C978;
    }
    MessageBox_UpdateAndDraw_00549EE0();

    if (g_MessageBoxResult_0075CAC8 == 1) {
        imp_PostQuitMessage(0);
    } else if (g_MessageBoxResult_0075CAC8 == 0) {
        cDMAudio_PlayFrontEndSound_004C5540(3, -1.0f);
        g_MessageBoxOpen_0075C948 = 0;
        SetMessageScreen_00549490(0);
    }
}

// @fn 0x0054A3B0 void()
extern "C" void DrawControllerUnplugged1_0054A3B0()
{
    DrawSystemMessage("DUALSH1");
}

// @fn 0x0054A400 void()
extern "C" void DrawControllerUnplugged2_0054A400()
{
    DrawSystemMessage("DUALSH2");
}

// @fn 0x0054A450 void()
extern "C" void DrawHeadsetMessage_0054A450()
{
    DrawSystemMessage("HSETDET");
}

// Acts on the answer: 0 opens the save slots for a new game, 1 starts the execution tutorial.
// @fn 0x0054A5F0 void()
extern "C" void UpdateNewGameScreen_0054A5F0()
{
    if (g_MessageBoxResult_0075CAC8 == 0) {
        SetMessageScreen_00549490(0);
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), true);
        String_t pageName;
        String_t_String_t_005FDE50(&pageName, "new game saveslots");
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), &pageName, 1);
        String_t_Dtor_005FDB40(&pageName);
    } else if (g_MessageBoxResult_0075CAC8 == 1) {
        SetMessageScreen_00549490(0);
        DrawFullScreenRect_00549FC0(0, 0, 0, 255);
        MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), false);
        ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t_GetInstance_00594D60(), true);
    }
}

// @fn 0x0054A680 void()
extern "C" void DrawInsertDisc_0054A680()
{
    DrawSystemMessage("DISC_01");
}

// @fn 0x0054A6D0 void()
extern "C" void DrawNoDisc_0054A6D0()
{
    DrawSystemMessage("NO_CDT");
}

// @fn 0x0054A720 void()
extern "C" void DrawWrongDisc_0054A720()
{
    DrawSystemMessage("DISC_03");
}

// Dirty disc message; falls back to built-in English when the text file has no XB2 entry.
// @fn 0x0054AA90 void()
extern "C" void DrawDiscError_0054AA90()
{
    static const char kEnglish[] = "There is a problem with the Manhunt disc you are using. It may be dirty or damaged.";

    DrawFullScreenRect_00549FC0(0, 0, 0, 255);
    const wchar16* text;
    if (strcmp(CText_GetTextAscii_0056B6F0(&g_GlobalText_0075FC9C, "XB2", nullptr), "Key Missing:XB2") == 0) {
        text = AsciiToWide_0056B9A0(kEnglish, (int32_t)strlen(kEnglish));
    } else {
        text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "XB2", nullptr);
    }
    ShowOnSystemOverlay(text);
}

// @fn 0x0054BC50 void()
extern "C" void DrawMessageXdiffi_0054BC50()
{
    DrawSystemMessage("XDIFFI");
}

// @fn 0x0054BCA0 void()
extern "C" void DrawMessageDashboard_0054BCA0()
{
    DrawSystemMessage("DASHBRD");
}

// @fn 0x00550050 void(ecx)
extern "C" void TvLayerInset_Dtor_00550050(TvLayerInset* self)
{
    AT(void*, self, 0) = vt_TvLayerInset_0066449C;
    for (uint32_t i = 0; i < (uint32_t)self->flashPictureCount; i++) {
        void* picture = self->flashPictures[i];
        if (picture) {
            CallThis<void>(VFUNC(picture, 0x00), picture, 1);  // deletes it
        }
    }
    self->flashPictures[0] = nullptr;
    self->flashPictures[1] = nullptr;
    self->flashPictures[2] = nullptr;
    self->flashPictures[3] = nullptr;
}

// Makes the pictures forget their cached textures.
// @fn 0x00550090 void(ecx)
extern "C" void TvLayerInset_ResetTextures_00550090(TvLayerInset* self)
{
    ((neo_Picture*)self->picture)->texture = nullptr;
    for (int32_t i = 0; i < 4; i++) {
        neo_Picture* picture = (neo_Picture*)self->flashPictures[i];
        if (picture) {
            picture->texture = nullptr;
        }
    }
}

// @fn 0x00550260 eax(ecx,s0:b)
extern "C" TvLayerInset* TvLayerInset_ScalarDeletingDtor_00550260(TvLayerInset* self, uint8_t flags)
{
    TvLayerInset_Dtor_00550050(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Only asks when there is progress to lose; otherwise goes straight to the default link.
// @fn 0x005505E0 void(ecx)
extern "C" void ConfirmNewGamePage_Update_005505E0(ConfirmNewGamePage* self)
{
    self->hasProgress = g_SaveProfile_007604B0->currentLevel >= 0 || g_SaveProfile_007604B0->nextLevel > 0;
    if (self->hasProgress) {
        Page_Update_00565E10(self);
    } else {
        MenuManager_t_OpenPageByName_00562B00(MenuManager_t_GetInstance_00562DF0(), AsString(&self->defaultLink), 1);
    }
}

// @fn 0x00550630 void(ecx)
extern "C" void ConfirmNewGamePage_Draw_00550630(ConfirmNewGamePage* self)
{
    if (self->hasProgress) {
        Page_Render_005640C0(self);
    }
}

// Reads one keyword of the menu file; returns what the base page made of it (0 = not its own).
// @fn 0x00550640 eax(ecx,s0,s1)
extern "C" int32_t ConfirmNewGamePage_ParseToken_00550640(ConfirmNewGamePage* self, String_t* token, CIniFileHandler* file)
{
    int32_t result = Page_ParseItem_00564E80(self, token, file);
    if (result == 0 && String_t_Equals_005FDA80(token, "DEFAULTLINK")) {
        CIniFileHandler_ReadQuotedString_0053BF40(file, AsString(&self->defaultLink));
    }
    return result;
}

// @fn 0x00550690 eax(ecx,s0:b)
extern "C" ConfirmNewGamePage* ConfirmNewGamePage_ScalarDeletingDtor_00550690(ConfirmNewGamePage* self, uint8_t flags)
{
    ConfirmNewGamePage_Dtor_00550590(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The original's limit is 5 although there is room for 4: a fifth is written past the object.
// @fn 0x00550750 void(ecx,s0,s1,s2)
extern "C" void TvLayerInset_AddFlashPicture_00550750(TvLayerInset* self, String_t* textureName, const Vec2* position, const Vec2* size)
{
    if ((uint32_t)self->flashPictureCount <= 4) {
        neo_Picture* picture = Picture_Create_0055CA50(textureName, position, size);
        void** pictures = self->flashPictures;
        pictures[self->flashPictureCount] = picture;
        self->flashPictureCount++;
    }
}

// The inset's memory is freed without running its destructor.
// @fn 0x00550780 void(ecx)
extern "C" void LayeredBackground_Dtor_00550780(LayeredBackground* self)
{
    self->vtable = (void**)vt_LayeredBackground_00664524;
    Mem_Free_00580EF0(self->inset);
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x158));
    BackgroundLayer* layers = &AT(BackgroundLayer, self, 0x80);
    for (int32_t i = 2; i >= 0; i--) {
        String_t_Dtor_005FDB40(&layers[i].textureName);
    }
    String_t_Dtor_005FDB40(&AT(String_t, self, 0x78));

    // The base class, neo::Item.
    self->vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40(AsString(&self->pictureName));
    String_t_Dtor_005FDB40(AsString(&self->textKey));
    String_t_Dtor_005FDB40(AsString(&self->name));
}

// @fn 0x005507F0 void(ecx)
extern "C" void LayeredBackground_LoadTextures_005507F0(LayeredBackground* self)
{
    BackgroundLayer* layers = &AT(BackgroundLayer, self, 0x80);
    for (int32_t i = 2; i >= 0; i--) {
        layers[i].texture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, layers[i].textureName.text);
    }
    AT(void*, self, 0x160) = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, AT(String_t, self, 0x158).text);
    self->blackoutTexture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "FE_blackout_fullscreen");
    self->whiteoutTexture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "FE_whiteout_fullscreen");
    if (self->inset) {
        CallThis<void>(VFUNC(self->inset, 0x0C), self->inset);
    }
    AT(bool, self, 0x154) = true;  // textures loaded
}

// @fn 0x00550990 void(ecx)
extern "C" void LayeredBackground_CreateTvInset_00550990(LayeredBackground* self)
{
    if (!self->inset) {
        void* memory = Mem_Alloc_00580ED0(0x54);
        self->inset = memory ? TvLayerInset_Ctor_00550220((TvLayerInset*)memory) : nullptr;
    }
}

// Like the original, does not survive a failed allocation.
// @fn 0x005509D0 void(ecx,s0,s1,s2)
extern "C" void LayeredBackground_CreateEyeInset_005509D0(LayeredBackground* self, String_t* textureName, const Vec2* position, const Vec2* size)
{
    if (!self->inset) {
        void* memory = Mem_Alloc_00580ED0(0x24);
        EyeLayerInset* inset = memory ? EyeLayerInset_Ctor_0053D590((EyeLayerInset*)memory) : nullptr;
        neo_Picture* picture = Picture_Create_0055CA50(textureName, position, size);
        CallThis<void>(VFUNC(inset, 0x00), inset, picture);  // set picture
        self->inset = inset;
    }
}

// Returns the background with that name, or null.
// @fn 0x00550E10 eax(ecx,s0)
extern "C" LayeredBackground* LayeredBackgroundManager_t_Find_00550E10(LayeredBackgroundManager_t* self, String_t* name)
{
    for (int32_t i = 0; i < 6; i++) {
        LayeredBackground* background = BackgroundAt(self, i);
        if (String_t_Equals_005FDA80(&AT(String_t, background, 0x78), name->text)) {
            return background;
        }
    }
    return nullptr;
}

// @fn 0x00550F50 eax(ecx,s0:b)
extern "C" LayeredBackground* LayeredBackground_ScalarDeletingDtor_00550F50(LayeredBackground* self, uint8_t flags)
{
    LayeredBackground_Dtor_00550780(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x00551350 eax(ecx)
extern "C" LayeredBackgroundManager_t* LayeredBackgroundManager_t_Ctor_00551350(LayeredBackgroundManager_t* self)
{
    for (int32_t i = 0; i < 6; i++) {
        LayeredBackground_Ctor_00550E60(BackgroundAt(self, i));
    }
    self->count = 0;
    return self;
}

// @fn 0x00551390 eax()
extern "C" LayeredBackgroundManager_t* LayeredBackgroundManager_t_GetInstance_00551390()
{
    if (!(g_LayeredBackgroundsInit_0075EE3C & 1)) {
        g_LayeredBackgroundsInit_0075EE3C |= 1;
        LayeredBackgroundManager_t_Ctor_00551350(&g_LayeredBackgrounds_0075E490);
        atexit(StaticDtorLayeredBackgroundManager_006366C0);
    }
    return &g_LayeredBackgrounds_0075E490;
}

// Frees the keys of the four transitions, which all layered pages share.
// @fn 0x00551470 void()
extern "C" void LayeredPage_DestroyTransitions_00551470()
{
    if (g_TransitionsCreated_0075EE4B == 1) {
        KeyFrameAnim_t_Dtor_00554A50(&g_SlideOutPositive_0075EE4C);
        KeyFrameAnim_t_Dtor_00554A50(&g_SlideInNegative_0075EE64);
        KeyFrameAnim_t_Dtor_00554A50(&g_SlideInPositive_0075EE7C);
        KeyFrameAnim_t_Dtor_00554A50(&g_SlideOutNegative_0075EE94);
    }
}

// Sets the flag from the word ENABLE or DISABLE; any other word leaves it alone.
// @fn 0x005514F0 void(s0,s1)
extern "C" void ParseEnableFlag_005514F0(bool* flag, String_t* word)
{
    if (String_t_Equals_005FDA80(word, "ENABLE")) {
        *flag = true;
    }
    if (String_t_Equals_005FDA80(word, "DISABLE")) {
        *flag = false;
    }
}

// @fn 0x005515A0 void(ecx)
extern "C" void LayeredPage_ScrollRight_005515A0(LayeredPage* self)
{
    if (self->background) {
        self->background->scrollTarget = 0.25f;
    }
}

// @fn 0x005515C0 void(ecx)
extern "C" void LayeredPage_ScrollLeft_005515C0(LayeredPage* self)
{
    if (self->background) {
        self->background->scrollTarget = -0.25f;
    }
}

// @fn 0x005515E0 void(ecx)
extern "C" void LayeredPage_ScrollStop_005515E0(LayeredPage* self)
{
    if (self->background) {
        self->background->scrollTarget = 0.0f;
    }
}

// Returns the animation of the page's current transition, or null when there is none.
// @fn 0x00551620 eax(ecx)
extern "C" KeyFrameAnim_t* LayeredPage_GetTransitionAnim_00551620(LayeredPage* self)
{
    switch (self->transition) {
    case 1:
        return &g_SlideOutPositive_0075EE4C;
    case 2:
        return &g_SlideOutNegative_0075EE94;
    case 3:
        return &g_SlideInPositive_0075EE7C;
    case 4:
        return &g_SlideInNegative_0075EE64;
    default:
        return nullptr;
    }
}

// Draws an item normally (0) or as alpha ghost (1), bold ghost (2) or warped (3). While
// effectsTimeLeft runs, and for effects this page has not enabled, it is drawn normally.
// @fn 0x00551730 void(ecx,s0,s1)
extern "C" void LayeredPage_DrawItemWithEffect_00551730(LayeredPage* self, const uint32_t* effectMode, neo_Item* item)
{
    uint32_t effect = *effectMode;
    // Four flags from +0x2D8, one per effect.
    if (0.0f < self->effectsTimeLeft || AT(uint8_t, self, 0x2D8 + effect) == 0) {
        effect = 0;
    }

    Vec2* offset = &AT(Vec2, self, 0x26C);
    switch (effect) {
    case 0:
        if (!g_HideNormalItems_0075EE45) {
            DrawItemAt_005534B0(offset, 1.0f, item);
        }
        break;
    case 1:
        if (!g_HideAlphaGhostItems_0075EE46) {
            DrawItemAlphaGhost_005534E0(offset, item);
        }
        break;
    case 2:
        if (!g_HideBoldGhostItems_0075EE47) {
            DrawItemBoldGhost_00553550(offset, item);
        }
        break;
    case 3:
        if (!g_HideWarpedItems_0075EE48) {
            DrawItemWarped_005535C0(offset, item);
        }
        break;
    }
}

// @fn 0x00551800 eax(ecx)
extern "C" int32_t LayeredPage_IsEntering_00551800(LayeredPage* self)
{
    return self->transition == 4 || self->transition == 3;
}

// @fn 0x00551820 eax(ecx)
extern "C" int32_t LayeredPage_IsLeaving_00551820(LayeredPage* self)
{
    return self->transition == 2 || self->transition == 1;
}

// @fn 0x005519E0 void(ecx)
extern "C" void LayeredPage_Dtor_005519E0(LayeredPage* self)
{
    self->vtable = (void**)vt_LayeredPage_00664674;
    RandomOverlay* overlay = self->overlay;
    if (overlay) {
        RandomOverlay_Dtor_00553A00(overlay);
        Mem_Free_00580EF0(overlay);
    }
    self->overlay = nullptr;
    if (self->title) {
        CallThis<void>(VFUNC(self->title, 0x00), self->title, 1);  // deletes it
    }
    self->title = nullptr;
    if (self->linesHeader) {
        CallThis<void>(VFUNC(self->linesHeader, 0x00), self->linesHeader, 1);
    }
    self->linesHeader = nullptr;
    LayeredPage_DestroyTransitions_00551470();
    String_t* backgroundNames = &AT(String_t, self, 0x27C);  // three
    for (int32_t i = 2; i >= 0; i--) {
        String_t_Dtor_005FDB40(&backgroundNames[i]);
    }
    Page_Dtor_00563AF0(self);
}

// Advances the running transition by one frame, or clears it when there is none.
// @fn 0x00551A70 void(ecx)
extern "C" void LayeredPage_UpdateTransition_00551A70(LayeredPage* self)
{
    KeyFrameAnim_t* anim = LayeredPage_GetTransitionAnim_00551620(self);
    if (anim) {
        self->transitionAnim = anim;
        float seconds = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
        self->transitionTime = seconds + self->transitionTime;
    } else {
        self->transitionAnim = nullptr;
        self->transitionTime = 0.0f;
    }
}
