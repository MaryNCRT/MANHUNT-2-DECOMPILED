// Scene selection page, its episode items, the execution tutorial and the frontend's static destructors.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BackgroundAnimManager_t.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/LayeredBackground.h"
#include "mh2/classes/LayeredBackgroundManager_t.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/MenuOption_t.h"
#include "mh2/classes/PageEffectSettings_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/neo_Command.h"
#include "mh2/classes/neo_Episode.h"
#include "mh2/classes/neo_ExecutionFrame.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Picture.h"
#include "mh2/classes/neo_SceneSelectionPage.h"
#include "mh2/classes/neo_StartLanguageSelectionPage.h"
#include "mh2/classes/tSampleInfo.h"

// One value the ALLOWSKIP key of a save page can have.
struct AllowSkipName {
    int32_t value;
    const char* name;
};

// What the page keeps per scene: four strings.
struct SceneRecord {
    String_t strings[4];
};

// Constructed as false and 0.5.
struct LightChangeState {
    bool flag;
    float value;
};

extern "C" {
word_t Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Allocate_005FDC90(String_t* self, int32_t length);
void* String_t_AssignString_005FDD40(String_t* self, uint8_t* other);
void String_t_Dtor_005FDB40(String_t* self);

void* Episode_Ctor_00566680(neo_Episode* self);
void Item_Dtor_005666A0(neo_Item* self);
uint32_t TextStyle_t_GetTextColour_0040FA36();
void LayeredPage_Dtor_005519E0(LayeredPage* self);
void LayeredBackground_Dtor_00550780(LayeredBackground* self);
void Page_Update_00565E10(neo_Page* self);
void Page_Render_005640C0(neo_Page* self);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void* MenuManager_t_GetFirstPageName_00561BC0();
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, String_t* name, int32_t openMode);
void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled);

void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
void cSampleManager_LoadExecuteBank_0042B410(cSampleManager* self);
bool cSampleManager_GetSampleInfo_007D5FB0(cSampleManager* self, int32_t bank, const char* name, tSampleInfo* info, int32_t a4);
void PlayOneShotEvent_004CE120(int32_t bank, int32_t index, float volume);
float RandomFloatInRange_0057DC70(float low, float high);

HudManager_t* HudManager_t_GetInstance_0041CD6C();
void HudManager_t_Reset_0055A320(HudManager_t* self);
void HudManager_t_ResetExecutionButtons_0055A220(HudManager_t* self);
word_t HudManager_t_GetItem_00559EF0(HudManager_t* self, word_t item);
void ExecutionFrame_SetBoxCount_005580D0(neo_ExecutionFrame* self, int32_t count);

void* ExecutionTutorial_t_Ctor_00594680(ExecutionTutorial_t* self);
void ExecutionTutorial_t_SaveTextState_00594690(ExecutionTutorial_t* self);
word_t ExecutionTutorial_t_RestoreTextState_005946E0(ExecutionTutorial_t* self);
void* CText_GetText_0056B730(CText* self, const char* key, int32_t a2);
void CTextOverlay_SetPositionAndSize_00589B80(CTextOverlay* self, float x, float y, float width, float height, int32_t a5);
void CTextOverlay_SetText_0058B2B0(CTextOverlay* self, void* text, int32_t a2, int32_t displayTime);
void CTextOverlay_Render_0058ACB0(CTextOverlay* self);

void* Sub_005FD720(void* self);
void Sub_006372A0();

extern AllowSkipName g_AllowSkipNames_006A8724[3];
extern cSampleManager g_SampleManager_006FC2E0;
extern int32_t g_InputEnabled_006B17C4;             // set to 1 when the frontend is left
extern CTextOverlay g_TextOverlayA_006B3FB8;
extern float g_TutorialFontScale_006CF058;
extern MenuManager_t g_MenuManager_0075F110;
extern LayeredBackgroundManager_t g_LayeredBackgrounds_0075E490;
extern KeyFrameAnim_t g_SlideOutPositive_0075EE4C;  // the four page transitions
extern KeyFrameAnim_t g_SlideInNegative_0075EE64;
extern KeyFrameAnim_t g_SlideInPositive_0075EE7C;
extern KeyFrameAnim_t g_SlideOutNegative_0075EE94;
extern PageEffectSettings_t g_PageEffectSettings_0075EEB0;
extern BackgroundAnimManager_t g_BackgroundAnims_0075EF14;
extern CText g_GlobalText_0075FC9C;
extern int32_t g_0076B328;                          // 1 skips the start language page
extern KeyEvent_t g_KeyEvents_0076BEA0[10];
extern ExecutionTutorial_t* g_ExecutionTutorial_0076DF5C;
extern LightChangeState g_LightChangeState_007976C8;
extern uint32_t g_LightChangeStateInit_007976D0;    // bit 0: constructed

extern uint8_t vt_neo_Item_00663E14[];
extern uint8_t vt_neo_Command_00665248[];
extern uint8_t vt_neo_SceneSelectionPage_00666004[];
}

// @abi 0x005FDB40 void(ecx)
// @abi 0x0040FA36 eax()
// @abi 0x005519E0 void(ecx)
// @abi 0x00550780 void(ecx)
// @abi 0x00565E10 void(ecx)
// @abi 0x005640C0 void(ecx)
// @abi 0x00562DF0 eax()
// @abi 0x00562B00 void(ecx,s0,s1)
// @abi 0x00562A80 void(ecx,s0:b)
// @abi 0x004C5540 void(s0,s1)
// @abi 0x0042B410 void(ecx)
// @abi 0x007D5FB0 al(ecx,s0,s1,s2,s3)
// @abi 0x004CE120 void(s0,s1,s2)
// @abi 0x0057DC70 st0(s0,s1)
// @abi 0x0041CD6C eax()
// @abi 0x0055A320 void(ecx)
// @abi 0x0055A220 void(ecx)
// @abi 0x005580D0 void(ecx,s0)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x00589B80 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x0058B2B0 void(ecx,s0,s1,s2)
// @abi 0x0058ACB0 void(ecx)

static const uint32_t kScenesPerRow = 5;

// The headers type string objects by their first member.
template <class T> static inline String_t* AsString(T* field) { return (String_t*)field; }

static inline uint32_t RowStart(uint32_t scene) { return scene / kScenesPerRow * kScenesPerRow; }

// One past the last scene of the row that begins at rowStart.
static inline uint32_t RowEnd(const neo_SceneSelectionPage* page, uint32_t rowStart)
{
    uint32_t end = rowStart + kScenesPerRow;
    return end < page->sceneCount ? end : page->sceneCount;
}

// Moves the selection to `scene`, wrapping inside the row of the current one.
static inline void SelectWrapped(neo_SceneSelectionPage* page, uint32_t scene)
{
    uint32_t start = RowStart(page->selectedScene);
    uint32_t count = RowEnd(page, start) - start;
    page->selectionChanged = true;
    page->selectedScene = (scene % count - start % count + count) % count + start;
}

// Keeps the selected scene inside its row, for a last row that is not full.
static inline void ClampToRow(neo_SceneSelectionPage* page)
{
    uint32_t first = RowStart(page->selectedScene);
    uint32_t last = RowEnd(page, first) - 1;
    uint32_t scene = page->selectedScene;
    if (scene < first) {
        scene = first;
    } else if (scene > last) {
        scene = last;
    }
    page->selectedScene = scene;
    page->selectionChanged = true;
}

static inline void DestroyCommand(neo_Command* command)
{
    command->vtable = (void**)vt_neo_Command_00665248;
    String_t_Dtor_005FDB40(AsString(&command->targetPageName));
    command->vtable = (void**)vt_neo_Item_00663E14;
    String_t_Dtor_005FDB40(AsString(&command->pictureName));
    String_t_Dtor_005FDB40(AsString(&command->textKey));
    String_t_Dtor_005FDB40(AsString(&command->name));
}

static inline void FreeKeys(KeyFrameAnim_t* anim)
{
    if (anim->begin) {
        Mem_Free_00580EF0(anim->begin);
    }
    anim->begin = nullptr;
    anim->end = nullptr;
    anim->capacity = nullptr;
}

// Turns the text of an ALLOWSKIP key into its value; false if the text is not known.
// @fn 0x005664D0 al(edi,s0)
extern "C" bool SaveGamesPage_ParseAllowSkip_005664D0(String_t* text, int32_t* value)
{
    for (int32_t i = 0; i < 3; i++) {
        if (String_t_Equals_005FDA80(text, g_AllowSkipNames_006A8724[i].name)) {
            *value = g_AllowSkipNames_006A8724[i].value;
            return true;
        }
    }
    return false;
}

// One past the last scene in the selected scene's row.
// @fn 0x00566650 eax(ecx)
extern "C" uint32_t SceneSelectionPage_GetRowEnd_00566650(neo_SceneSelectionPage* self)
{
    return RowEnd(self, RowStart(self->selectedScene));
}

// Subtracts `amount` from red, green and blue (not below 0) and keeps alpha.
// @fn 0x005666E0 eax(s0,s1,s2:w)
extern "C" uint8_t* Episode_DarkenColour_005666E0(uint8_t* out, uint32_t colour, uint16_t amount)
{
    for (int32_t i = 0; i < 3; i++) {
        // 16-bit arithmetic: a negative result wraps to a large number
        uint16_t component = (uint16_t)((uint8_t)(colour >> (8 * i)) - amount);
        out[i] = component > 0xFF ? 0 : (uint8_t)component;
    }
    out[3] = (uint8_t)(colour >> 24);
    return out;
}

// Makes a selectable episode item. Does not survive a failed allocation, as in the original.
// @fn 0x00566760 eax(s0,s1,s2)
extern "C" neo_Episode* Episode_Create_00566760(uint8_t* name, uint8_t* textKey, const Vec2* position)
{
    neo_Episode* episode = (neo_Episode*)Mem_Alloc_00580ED0(0x7C);
    if (episode) {
        episode = (neo_Episode*)Episode_Ctor_00566680(episode);
    }
    String_t_AssignString_005FDD40(AsString(&episode->name), name);
    String_t_AssignString_005FDD40(AsString(&episode->textKey), textKey);
    episode->x = position->x;
    episode->y = position->y;
    AT(uint32_t, episode, 0x18) = TextStyle_t_GetTextColour_0040FA36();     // red, green, blue, alpha
    episode->selectable = true;
    return episode;
}

// Remembers an item called "levelName" as the next of the page's level name texts.
// @fn 0x00566890 void(ecx,s0,s1)
extern "C" void SceneSelectionPage_AddLevelNameItem_00566890(neo_SceneSelectionPage* self, neo_Item* item, int32_t* count)
{
    if (!item) {
        return;
    }
    if (String_t_Equals_005FDA80(AsString(&item->name), "levelName")) {
        String_t_Allocate_005FDC90(AsString(&item->textKey), 15);
        self->levelNameItems[*count] = item;
        *count += 1;
        return;
    }
    String_t_Equals_005FDA80(AsString(&item->name), "group");   // result unused in the original
}

// @fn 0x005668F0 void(ecx)
extern "C" void SceneSelectionPage_SelectNextScene_005668F0(neo_SceneSelectionPage* self)
{
    cDMAudio_PlayFrontEndSound_004C5540(0, -1.0f);
    SelectWrapped(self, self->selectedScene + 1);
}

// From the very first scene it goes to scene 4, even if there are fewer.
// @fn 0x00566960 void(ecx)
extern "C" void SceneSelectionPage_SelectPreviousScene_00566960(neo_SceneSelectionPage* self)
{
    cDMAudio_PlayFrontEndSound_004C5540(0, -1.0f);
    if (self->selectedScene == 0) {
        self->selectedScene = 4;
        self->selectionChanged = true;
        return;
    }
    SelectWrapped(self, self->selectedScene - 1);
}

// Moves the highlight from the old item to the new one (either may be null).
// @fn 0x005669F0 void(ecx,s0)
extern "C" void SceneSelectionPage_SetSelectedItem_005669F0(neo_SceneSelectionPage* self, neo_Item* item)
{
    void* previous = self->selectedItem;
    if (previous == item) {
        return;
    }
    if (previous) {
        CallThis<void>(VFUNC(previous, 0x10), previous, (int32_t)0);    // SetSelected
    }
    self->selectedItem = item;
    if (item) {
        CallThis<void>(VFUNC(item, 0x10), item, (int32_t)1);
    }
}

// Forgets the cached textures of the level picture and the inset picture.
// @fn 0x00566E00 void(ecx)
extern "C" void SceneSelectionPage_ClearPictures_00566E00(neo_SceneSelectionPage* self)
{
    if (self->levelPicture) {
        ((neo_Picture*)self->levelPicture)->texture = nullptr;
    }
    if (self->insetPicture) {
        ((neo_Picture*)self->insetPicture)->texture = nullptr;
    }
}

// @fn 0x00566E20 eax(ecx,s0:b)
extern "C" neo_Item* Episode_ScalarDeletingDtor_00566E20(neo_Item* self, uint8_t flags)
{
    Item_Dtor_005666A0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x005670B0 void(ecx)
extern "C" void SceneSelectionPage_Dtor_005670B0(neo_SceneSelectionPage* self)
{
    self->vtable = (void**)vt_neo_SceneSelectionPage_00666004;

    SceneRecord* scenes = &AT(SceneRecord, self, 0x418);
    for (int32_t scene = 99; scene >= 0; scene--) {
        for (int32_t i = 3; i >= 0; i--) {
            String_t_Dtor_005FDB40(&scenes[scene].strings[i]);
        }
    }
    String_t_Dtor_005FDB40(AsString(&self->transitionName));
    DestroyCommand(&AT(neo_Command, self, 0x37C));
    DestroyCommand(&AT(neo_Command, self, 0x2F8));
    LayeredPage_Dtor_005519E0(self);
}

// @fn 0x00567190 eax(ecx,s0:b)
extern "C" neo_SceneSelectionPage* SceneSelectionPage_ScalarDeletingDtor_00567190(neo_SceneSelectionPage* self, uint8_t flags)
{
    SceneSelectionPage_Dtor_005670B0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// One row down; past the last row it starts again in the first, same column. If the last row is full
// (scene count a multiple of 5) the original does not wrap: it ends on the last scene.
// @fn 0x005671B0 void(ecx)
extern "C" void SceneSelectionPage_SelectNextRowOfScenes_005671B0(neo_SceneSelectionPage* self)
{
    cDMAudio_PlayFrontEndSound_004C5540(1, -1.0f);
    self->selectedScene += kScenesPerRow;
    uint32_t start = RowStart(self->selectedScene);
    if (RowEnd(self, start) < start) {
        self->selectedScene %= kScenesPerRow;
    }
    ClampToRow(self);
}

// One row up; from the first row it goes to the last, same column if there is a scene.
// If the last row is full (scene count a multiple of 5) it ends on the last scene instead.
// @fn 0x00567260 void(ecx)
extern "C" void SceneSelectionPage_SelectPreviousRowOfScenes_00567260(neo_SceneSelectionPage* self)
{
    cDMAudio_PlayFrontEndSound_004C5540(1, -1.0f);
    if (self->selectedScene < kScenesPerRow) {
        self->selectedScene += RowStart(self->sceneCount);
    } else {
        self->selectedScene -= kScenesPerRow;
    }
    ClampToRow(self);
}

// Leaves for the first menu page at once when no language has to be chosen.
// @fn 0x00567930 void(ecx)
extern "C" void StartLanguageSelectionPage_Update_00567930(neo_StartLanguageSelectionPage* self)
{
    if (g_0076B328 == 1) {
        MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
        String_t* firstPage = (String_t*)MenuManager_t_GetFirstPageName_00561BC0();
        MenuManager_t_OpenPageByName_00562B00(menu, firstPage, 1);
        MenuManager_t_SetNoiseLayersEnabled_00562A80(menu, true);
    }
    Page_Update_00565E10(self);
}

// @fn 0x00567970 void(ecx)
extern "C" void StartLanguageSelectionPage_Render_00567970(neo_StartLanguageSelectionPage* self)
{
    if (g_0076B328 != 1) {
        Page_Render_005640C0(self);
    }
}

// Begins the execution tutorial, unless it is already running.
// @fn 0x00594730 void(ecx,s0:b)
extern "C" void ExecutionTutorial_t_Start_00594730(ExecutionTutorial_t* self, bool newGameAfter)
{
    if (self->textStateSaved) {
        return;
    }
    ExecutionTutorial_t_SaveTextState_00594690(self);
    cSampleManager_LoadExecuteBank_0042B410(&g_SampleManager_006FC2E0);
    AT(bool, self, 0x21) = newGameAfter;     // the end of the tutorial starts a new game
    self->gesture = 1;
    self->repeatCount = 0;
    self->textStateSaved = true;
    self->state = 0;
    HudManager_t_Reset_0055A320(HudManager_t_GetInstance_0041CD6C());
    HudManager_t_ResetExecutionButtons_0055A220(HudManager_t_GetInstance_0041CD6C());
    word_t frame = HudManager_t_GetItem_00559EF0(HudManager_t_GetInstance_0041CD6C(), 12);
    ExecutionFrame_SetBoxCount_005580D0((neo_ExecutionFrame*)frame, 3);
    self->failed = false;
}

// The text key that explains a mouse gesture.
// @fn 0x00594860 eax(s0)
extern "C" const char* ExecutionTutorial_t_GetGestureTextKey_00594860(int32_t gesture)
{
    switch (gesture) {
    case 1: return "EXTUTWR_PC";
    case 2: return "EXTUTWL_PC";
    case 3: return "EXTUTWF_PC";
    case 4: return "EXTUTWD_PC";
    case 5: return "EXTUTSH_PC";
    case 6: return "EXTUTG_PC";
    case 7: return "EXTUTDL_PC";
    case 8: return "EXTUTSA_PC";
    case 9: return "EXTUTB_PC";
    default: return "NOTHING";
    }
}

// Goes to state 4 when the key with scan code 1 (Escape) was just pressed.
// @fn 0x005948F0 void(ecx)
extern "C" void ExecutionTutorial_t_CheckPause_005948F0(ExecutionTutorial_t* self)
{
    if (g_InputEnabled_006B17C4 == 0) {
        return;
    }
    for (int32_t i = 0; i < 10; i++) {
        const KeyEvent_t& event = g_KeyEvents_0076BEA0[i];
        if (event.scanCode == 1) {
            if (event.pressed != 0) {
                cDMAudio_PlayFrontEndSound_004C5540(2, -1.0f);
                self->state = 4;
            }
            return;
        }
        if (event.scanCode == 0xFF) {   // end of the list
            return;
        }
    }
}

// Draws one tutorial text with the shared overlay, then puts the overlay's own settings back.
// In state 0 the text is wide and `x` is ignored.
// @fn 0x00594950 void(ecx,s0,s1,s2,s3:b)
extern "C" void ExecutionTutorial_t_DrawText_00594950(ExecutionTutorial_t* self, const char* key, float x, float y, bool highlighted)
{
    CTextOverlay* overlay = &g_TextOverlayA_006B3FB8;
    void* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, 0);
    ExecutionTutorial_t_RestoreTextState_005946E0(self);
    overlay->alignCenter = true;
    float width = 0.4f;
    if (self->state == 0) {
        width = 0.7f;
        x = 0.15f;
    }
    CTextOverlay_SetPositionAndSize_00589B80(overlay, x, y, width, 0.25f, 0);
    if (highlighted) {
        AT(uint32_t, overlay->textColour, 0) = 0xFF0000FF;  // opaque red
        overlay->fontScaleX = g_TutorialFontScale_006CF058;
        overlay->fontScaleY = g_TutorialFontScale_006CF058;
    }
    CTextOverlay_SetText_0058B2B0(overlay, text, 0, -1);
    CTextOverlay_Render_0058ACB0(overlay);
    ExecutionTutorial_t_RestoreTextState_005946E0(self);
}

// Plays a sound of the execution bank at the effects volume.
// @fn 0x00594C20 void(ecx,s0)
extern "C" void ExecutionTutorial_t_PlaySound_00594C20(ExecutionTutorial_t* self, const char* name)
{
    (void)self;
    tSampleInfo info;
    if (cSampleManager_GetSampleInfo_007D5FB0(&g_SampleManager_006FC2E0, 1, name, &info, 1)) {
        float volume = (float)(g_SampleManager_006FC2E0.effectsMasterVolume / 127.0);
        PlayOneShotEvent_004CE120(1, info.index, volume);
    }
}

// @fn 0x00594D60 eax()
extern "C" ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60()
{
    if (!g_ExecutionTutorial_0076DF5C) {
        ExecutionTutorial_t* tutorial = (ExecutionTutorial_t*)Mem_Alloc_00580ED0(0x50);
        if (tutorial) {
            tutorial = (ExecutionTutorial_t*)ExecutionTutorial_t_Ctor_00594680(tutorial);
        }
        g_ExecutionTutorial_0076DF5C = tutorial;
    }
    return g_ExecutionTutorial_0076DF5C;
}

// Plays the falling sound half of the time.
// @fn 0x00595000 void(ecx)
extern "C" void ExecutionTutorial_t_PlayFalls_00595000(ExecutionTutorial_t* self)
{
    if (RandomFloatInRange_0057DC70(0.0f, 100.0f) > 50.0f) {
        ExecutionTutorial_t_PlaySound_00594C20(self, "FALLS");
    }
}

// The one light change state, constructed on first use.
// @fn 0x004031D8 eax()
extern "C" LightChangeState* GetLightChangeState_004031D8()
{
    if (!(g_LightChangeStateInit_007976D0 & 1)) {
        g_LightChangeStateInit_007976D0 |= 1;
        Sub_005FD720(&g_LightChangeState_007976C8);
        atexit(Sub_006372A0);
    }
    return &g_LightChangeState_007976C8;
}

// @fn 0x006366C0 void()
extern "C" void StaticDtorLayeredBackgroundManager_006366C0()
{
    LayeredBackground* backgrounds = (LayeredBackground*)g_LayeredBackgrounds_0075E490.backgrounds;
    for (int32_t i = 5; i >= 0; i--) {
        LayeredBackground_Dtor_00550780(&backgrounds[i]);
    }
}

// @fn 0x006366D0 void()
extern "C" void StaticDtorSlideInNegative_006366D0()
{
    FreeKeys(&g_SlideInNegative_0075EE64);
}

// @fn 0x00636710 void()
extern "C" void StaticDtorSlideInPositive_00636710()
{
    FreeKeys(&g_SlideInPositive_0075EE7C);
}

// @fn 0x00636750 void()
extern "C" void StaticDtorSlideOutNegative_00636750()
{
    FreeKeys(&g_SlideOutNegative_0075EE94);
}

// @fn 0x00636790 void()
extern "C" void StaticDtorSlideOutPositive_00636790()
{
    FreeKeys(&g_SlideOutPositive_0075EE4C);
}

// @fn 0x006367D0 void()
extern "C" void StaticDtorPageEffectSettings_006367D0()
{
    String_t* strings = &AT(String_t, &g_PageEffectSettings_0075EEB0, 0x34);
    for (int32_t i = 4; i >= 0; i--) {
        String_t_Dtor_005FDB40(&strings[i]);
    }
}

// Deletes the ten background animations; the pointers stay as they are.
// @fn 0x006367E0 void()
extern "C" void StaticDtorBackgroundAnimManager_006367E0()
{
    for (int32_t i = 0; i < 10; i++) {
        BackgroundAnim_t* anim = (BackgroundAnim_t*)g_BackgroundAnims_0075EF14.anims[i];
        if (anim) {
            String_t_Dtor_005FDB40(AsString(&anim->name));
            Mem_Free_00580EF0(anim);
        }
    }
    g_BackgroundAnims_0075EF14.count = 0;
}

// @fn 0x00636890 void()
extern "C" void StaticDtorMenuManager_00636890()
{
    String_t_Dtor_005FDB40(AsString(&g_MenuManager_0075F110.colourRampName));
    MenuOption_t* options = &AT(MenuOption_t, &g_MenuManager_0075F110, 0xF8);
    for (int32_t i = 49; i >= 0; i--) {
        String_t_Dtor_005FDB40(AsString(&options[i].name));
    }
}
