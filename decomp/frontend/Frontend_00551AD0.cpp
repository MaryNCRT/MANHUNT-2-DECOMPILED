// Menu pages of the front end: the layered pages with their slide transitions, ghosted items
// and random overlay sprites, the tiled texture and background animations, and the controller,
// default settings and quit confirmation pages.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/BackgroundAnimManager_t.h"
#include "mh2/classes/BackgroundAnim_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/LayeredBackground.h"
#include "mh2/classes/LayeredPage.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/PageEffectSettings_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/RandomOverlay.h"
#include "mh2/classes/StartPageMH.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TexAnimator.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/neo_ConfirmIngameQuitPage.h"
#include "mh2/classes/neo_ControllerPage.h"
#include "mh2/classes/neo_DefaultSettingsPage.h"
#include "mh2/classes/neo_Item.h"
#include "mh2/classes/neo_Page.h"
#include "mh2/classes/neo_Picture.h"

// What PageEffectSettings_t holds; the menu files fill it in.
struct PageEffectValues {
    Vec2 warpOffset;
    float warpAlpha;
    Vec2 boldGhostOffset;
    Vec2 alphaGhostOffset;
    float alphaGhostAlpha;
    float overlaySizeMin;
    float overlaySizeMax;
    float overlayTimeMin;
    float overlayTimeMax;
    float overlayExposureTime;
    String_t overlayTextures[5];
};
MH2_OFFSET(PageEffectValues, boldGhostOffset, 0xC);
MH2_OFFSET(PageEffectValues, alphaGhostOffset, 0x14);
MH2_OFFSET(PageEffectValues, overlaySizeMin, 0x20);
MH2_OFFSET(PageEffectValues, overlayTextures, 0x34);
MH2_SIZE(PageEffectValues, 0x5C);

// One of the five sprites of a RandomOverlay.
struct OverlaySprite {
    void* texture;
    float x;
    float y;
    float size;
    float exposureTimeLeft;  // a shown sprite is placed anew when this runs out
    float hiddenTimeLeft;    // a hidden one when this does
    bool shown;
    uint8_t unk_19[3];
};
MH2_SIZE(OverlaySprite, 0x1C);

enum {
    kOverlaySpriteCount = 5,
    kBackgroundAnimSlots = 10,
    kFrontendInGame = 2,

    // neo_Page transition: a page leaves one way while its target enters from the other side.
    kLeavePositive = 1,
    kLeaveNegative = 2,
    kEnterPositive = 3,
    kEnterNegative = 4,

    // TexAnimator direction
    kTilesHorizontal = 0,
    kTilesVertical = 1,
    kTilesDiagonal = 2,

    // Byte offsets of virtual functions.
    SCALAR_DELETING_DTOR = 0x0,
    TIMER_GET_TIME = 0x4,
    ITEM_RENDER = 0xC,
};

extern "C" {
float RandomFloat_00401040();
int32_t GetFrontendMode_004103A7();
PageEffectValues* PageEffectSettings_t_GetInstance_0042B033();
void NullStub_004E1150();
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);
void LayeredBackground_LoadTextures_005507F0(LayeredBackground* self);
KeyFrameAnim_t* LayeredPage_GetTransitionAnim_00551620(LayeredPage* self);
void LayeredPage_DrawItemWithEffect_00551730(LayeredPage* self, const uint32_t* effectMode, neo_Item* item);
bool LayeredPage_IsIdle_00551840(LayeredPage* self);
void LayeredPage_Dtor_005519E0(LayeredPage* self);
void LayeredPage_OnEnter_00551B90(LayeredPage* self, int32_t active, int32_t transition);
void LayeredPage_UpdateEffects_00551BC0(LayeredPage* self);
void LayeredPage_Draw_00552340(LayeredPage* self);
void KeyFrameAnim_t_BuildSlideOut_00552F10(KeyFrameAnim_t* anim, float from, float to, float duration);
void KeyFrameAnim_t_BuildSlideIn_00552FB0(KeyFrameAnim_t* anim, float from, float to, float duration);
void StartPageMH_Dtor_00554E90(StartPageMH* self);
void* BackgroundAnim_t_Ctor_005562F0(BackgroundAnim_t* self);
void* BackgroundAnimManager_t_Ctor_00556370(BackgroundAnimManager_t* self);
void BackgroundAnim_t_Parse_005563F0(BackgroundAnim_t* self, CIniFileHandler* file);
void ControllerPage_Dtor_00557330(neo_ControllerPage* self);
void MenuManager_t_OpenPageNoHistory_00562250(MenuManager_t* self, int32_t page, int32_t transition, uint8_t openMode);
int32_t MenuManager_t_GetOptionValue_00562510(MenuManager_t* self, const String_t* name);
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
void Page_Dtor_00563AF0(neo_Page* self);
void Page_Render_005640C0(neo_Page* self);
void Page_AlignItem_005644C0(neo_Page* self, neo_Item* item);
void Page_AlignItems_005646B0(neo_Page* self);
void Page_SelectItemByName_005647E0(neo_Page* self, const String_t* name);
void Page_Activate_005648F0(neo_Page* self, uint8_t restartBackground, int32_t transition);
void Page_Update_00565E10(neo_Page* self);
Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);
void* ReturnThis_0056ABD0(void* self);
void* Mem_Alloc_00580ED0(int32_t size);
void Mem_Free_00580EF0(void* memory);
void* String_t_String_t_005FDA60(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void String_t_Dtor_005FDB40(String_t* self);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void StaticDtorPageEffectSettings_006367D0();
void StaticDtorBackgroundAnimManager_006367E0();

// Defined further down.
void RandomOverlay_LoadSettings_005536B0(RandomOverlay* self);

extern uint8_t vt_RandomOverlay_00664734[];
extern uint8_t vt_neo_ConfirmIngameQuitPage_0066490C[];

extern float g_JitterAmount_0075A93C;
extern TextureManager_t g_TextureManager_0075BDB8;
extern uint8_t g_TransitionsCreated_0075EE4B;
extern KeyFrameAnim_t g_SlideOutPositive_0075EE4C;  // the four page transitions
extern KeyFrameAnim_t g_SlideInNegative_0075EE64;
extern KeyFrameAnim_t g_SlideInPositive_0075EE7C;
extern KeyFrameAnim_t g_SlideOutNegative_0075EE94;
extern PageEffectValues g_PageEffectSettings_0075EEB0;
extern uint32_t g_PageEffectSettingsGuard_0075EF0C;
extern BackgroundAnimManager_t g_BackgroundAnims_0075EF14;
extern uint32_t g_BackgroundAnimsGuard_0075EF40;
extern String_t g_ControllerBTextureName_0075EF44;
extern String_t g_ControllerTextureName_0075EF4C;
extern int32_t g_Paused_0078949C;
extern uint8_t* g_GameApp_0079E700;
}
// @abi 0x00401040 st0()
// @abi 0x004103A7 eax()
// @abi 0x0042B033 eax()
// @abi 0x004E1150 void()
// @abi 0x004EBA80 void(ecx,s0)
// @abi 0x005507F0 void(ecx)
// @abi 0x00551620 eax(ecx)
// @abi 0x00551730 void(ecx,s0,s1)
// @abi 0x00551840 al(ecx)
// @abi 0x005519E0 void(ecx)
// @abi 0x00551B90 void(ecx,s0,s1)
// @abi 0x00551BC0 void(ecx)
// @abi 0x00552340 void(ecx)
// @abi 0x00552F10 void(s0,s1,s2,s3)
// @abi 0x00552FB0 void(s0,s1,s2,s3)
// @abi 0x00554E90 void(ecx)
// @abi 0x005562F0 eax(ecx)
// @abi 0x00556370 eax(ecx)
// @abi 0x005563F0 void(ecx,s0)
// @abi 0x00557330 void(ecx)
// @abi 0x00562250 void(ecx,s0,s1,s2:b)
// @abi 0x00562510 eax(ecx,s0)
// @abi 0x00562DF0 eax()
// @abi 0x00563AF0 void(ecx)
// @abi 0x005640C0 void(ecx)
// @abi 0x005644C0 void(ecx,s0)
// @abi 0x005646B0 void(ecx)
// @abi 0x005647E0 void(ecx,s0)
// @abi 0x005648F0 void(ecx,s0:b,s1)
// @abi 0x00565E10 void(ecx)
// @abi 0x00569630 eax(ecx,s0)
// @abi 0x0056ABD0 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x005FDA80 al(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDE50 eax(ecx,s0)

// Returns what the list's cursor points at and moves the cursor on; null at the end.
static void* TakeNext(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (node == nullptr) {
        return nullptr;
    }
    void* data = node->data;
    list->cursor = node->next;
    return data;
}

// The two key lists of the controller page.
static PtrList_t* CurrentKeys(neo_ControllerPage* self)
{
    return (PtrList_t*)&self->currentKeysCount;
}

static PtrList_t* AlternateKeys(neo_ControllerPage* self)
{
    return (PtrList_t*)&self->alternateKeysCount;
}

// The value chosen for the "controller setup" option; nonzero for the alternate keys.
static int32_t GetControllerSetup()
{
    String_t option;
    String_t_String_t_005FDE50(&option, "controller setup");
    int32_t setup = MenuManager_t_GetOptionValue_00562510(MenuManager_t_GetInstance_00562DF0(), &option);
    String_t_Dtor_005FDB40(&option);
    return setup;
}

static uint32_t GetAppTime()
{
    void* timer = AT(void*, g_GameApp_0079E700, 0xC);
    return CallThis<uint32_t>(VFUNC(timer, TIMER_GET_TIME), timer);
}

// Leaves the page for its target page, which enters with the opposite transition.
// @fn 0x00551530 al(ecx,s0)
extern "C" bool LayeredPage_StartTransition_00551530(LayeredPage* self, int32_t transition)
{
    self->transition = transition;
    self->active = true;
    if (transition == kLeavePositive) {
        MenuManager_t_OpenPageNoHistory_00562250((MenuManager_t*)self->manager, self->targetPage, kEnterNegative,
                                                 self->openMode);
    } else if (transition == kLeaveNegative) {
        MenuManager_t_OpenPageNoHistory_00562250((MenuManager_t*)self->manager, self->targetPage, kEnterPositive,
                                                 self->openMode);
    }
    self->transitionDone = false;
    return true;
}

// Flashes the background white for a quarter of a second.
// @fn 0x00551580 void(ecx)
extern "C" void LayeredPage_FlashWhite_00551580(LayeredPage* self)
{
    if (self->background != nullptr) {
        self->background->whiteoutTimer = 0.25f;
    }
}

// Loads the textures of the background and of the random overlay, where the page has them.
// @fn 0x00551850 void(ecx)
extern "C" void LayeredPage_LoadTextures_00551850(LayeredPage* self)
{
    NullStub_004E1150();
    if (self->background != nullptr) {
        LayeredBackground_LoadTextures_005507F0(self->background);
    }
    if (self->overlay != nullptr) {
        RandomOverlay_LoadSettings_005536B0(self->overlay);
    }
}

// Starts the animation that belongs to the page's transition.
// @fn 0x00551AD0 void(ecx)
extern "C" void LayeredPage_StartTransitionAnim_00551AD0(LayeredPage* self)
{
    KeyFrameAnim_t* anim = LayeredPage_GetTransitionAnim_00551620(self);
    self->transitionTime = 0.0f;
    self->transitionAnim = anim;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00551B70 eax(ecx,s0:b)
extern "C" LayeredPage* LayeredPage_ScalarDeletingDtor_00551B70(LayeredPage* self, uint8_t flags)
{
    LayeredPage_Dtor_005519E0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates the page itself only while no transition runs; the effects always.
// @fn 0x00551FB0 void(ecx)
extern "C" void LayeredPage_Update_00551FB0(LayeredPage* self)
{
    if (LayeredPage_IsIdle_00551840(self)) {
        Page_Update_00565E10(self);
    }
    LayeredPage_UpdateEffects_00551BC0(self);
}

// Builds the four page transitions the first time a layered page is made.
// @fn 0x00553050 void()
extern "C" void LayeredPage_InitTransitions_00553050()
{
    if (g_TransitionsCreated_0075EE4B != 0) {
        return;
    }
    KeyFrameAnim_t_BuildSlideOut_00552F10(&g_SlideOutPositive_0075EE4C, 0.0f, 7.0f, 0.25f);
    KeyFrameAnim_t_BuildSlideIn_00552FB0(&g_SlideInNegative_0075EE64, -7.0f, 0.0f, 0.25f);
    KeyFrameAnim_t_BuildSlideIn_00552FB0(&g_SlideInPositive_0075EE7C, 7.0f, 0.0f, 0.25f);
    KeyFrameAnim_t_BuildSlideOut_00552F10(&g_SlideOutNegative_0075EE94, 0.0f, -7.0f, 0.25f);
    g_TransitionsCreated_0075EE4B = 1;
}

// Draws the item at a page offset, faded.
// @fn 0x005534B0 void(s0,s1,s2)
extern "C" void DrawItemAt_005534B0(const Vec2* offset, float fade, neo_Item* item)
{
    item->fade = fade;
    item->pageOffsetX = offset->x;
    item->pageOffsetY = offset->y;
    CallThis<void>(VFUNC(item, ITEM_RENDER), item);
}

// Draws the item and a faded copy beside it.
// @fn 0x005534E0 void(s0,s1)
extern "C" void DrawItemAlphaGhost_005534E0(const Vec2* offset, neo_Item* item)
{
    Vec2 ghostOffset = PageEffectSettings_t_GetInstance_0042B033()->alphaGhostOffset;
    float ghostAlpha = PageEffectSettings_t_GetInstance_0042B033()->alphaGhostAlpha;
    DrawItemAt_005534B0(offset, 1.0f, item);
    ghostOffset.x = offset->x + ghostOffset.x;
    ghostOffset.y = offset->y + ghostOffset.y;
    DrawItemAt_005534B0(&ghostOffset, ghostAlpha, item);
}

// Draws the item twice at full strength, the second time a little to the side.
// @fn 0x00553550 void(s0,s1)
extern "C" void DrawItemBoldGhost_00553550(const Vec2* offset, neo_Item* item)
{
    Vec2 ghostOffset = PageEffectSettings_t_GetInstance_0042B033()->boldGhostOffset;
    DrawItemAt_005534B0(offset, 1.0f, item);
    ghostOffset.x = offset->x + ghostOffset.x;
    ghostOffset.y = offset->y + ghostOffset.y;
    DrawItemAt_005534B0(&ghostOffset, 1.0f, item);
}

// Draws the item once, shifted and faded.
// @fn 0x005535C0 void(s0,s1)
extern "C" void DrawItemWarped_005535C0(const Vec2* offset, neo_Item* item)
{
    Vec2 warpOffset = PageEffectSettings_t_GetInstance_0042B033()->warpOffset;
    PageEffectValues* settings = PageEffectSettings_t_GetInstance_0042B033();
    warpOffset.x = offset->x + warpOffset.x;
    warpOffset.y = offset->y + warpOffset.y;
    DrawItemAt_005534B0(&warpOffset, settings->warpAlpha, item);
}

// Moves the position by the jitter amount, each axis with an even chance.
// @fn 0x00553610 void(s0)
extern "C" void JitterPosition_00553610(Vec2* position)
{
    float amount = g_JitterAmount_0075A93C;
    float roll = (float)((double)RandomFloat_00401040() * 2.0);
    float moveX = roll > 1.0f ? 0.0f : amount;
    roll = (float)((double)RandomFloat_00401040() * 2.0);
    float moveY = roll > 1.0f ? 0.0f : amount;
    position->x += moveX;
    position->y += moveY;
}

// Looks up the five overlay textures and copies the size and time ranges of the menu files.
// @fn 0x005536B0 void(ecx)
extern "C" void RandomOverlay_LoadSettings_005536B0(RandomOverlay* self)
{
    PageEffectValues* settings = PageEffectSettings_t_GetInstance_0042B033();
    OverlaySprite* sprites = (OverlaySprite*)self->sprites;
    for (int32_t i = 0; i < kOverlaySpriteCount; i++) {
        sprites[i].texture =
            TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, settings->overlayTextures[i].text);
    }
    self->sizeMin = settings->overlaySizeMin;
    self->sizeMax = settings->overlaySizeMax;
    self->timeMin = settings->overlayTimeMin;
    self->timeMax = settings->overlayTimeMax;
    self->texturesLoaded = true;
    self->exposureTime = settings->overlayExposureTime;
}

// @fn 0x00553930 eax(ecx)
extern "C" RandomOverlay* RandomOverlay_Ctor_00553930(RandomOverlay* self)
{
    self->vtable = (void**)vt_RandomOverlay_00664734;
    self->texturesLoaded = false;
    self->positionsBegin = nullptr;
    self->positionsEnd = nullptr;
    self->positionsCapacity = nullptr;
    OverlaySprite* sprites = (OverlaySprite*)self->sprites;
    for (int32_t i = 0; i < kOverlaySpriteCount; i++) {
        sprites[i].texture = nullptr;
        sprites[i].x = 0.0f;
        sprites[i].y = 0.0f;
        sprites[i].size = 0.0f;
        sprites[i].exposureTimeLeft = 0.0f;
        sprites[i].hiddenTimeLeft = 0.0f;
        sprites[i].shown = false;
    }
    self->sizeMin = 0.0f;
    self->sizeMax = 0.0f;
    self->timeMin = 0.0f;
    self->timeMax = 0.0f;
    self->exposureTime = 0.1f;
    return self;
}

// Frees the position vector: first emptied by swapping it out, then destroyed as a member.
// @fn 0x00553A00 void(ecx)
extern "C" void RandomOverlay_Dtor_00553A00(RandomOverlay* self)
{
    self->vtable = (void**)vt_RandomOverlay_00664734;
    void* positions = self->positionsBegin;
    self->positionsBegin = nullptr;
    self->positionsEnd = nullptr;
    self->positionsCapacity = nullptr;
    if (positions != nullptr) {
        Mem_Free_00580EF0(positions);
    }
    if (self->positionsBegin != nullptr) {
        Mem_Free_00580EF0(self->positionsBegin);
    }
    self->positionsBegin = nullptr;
    self->positionsEnd = nullptr;
    self->positionsCapacity = nullptr;
}

// Clears the offsets and overlay ranges; the two alphas and the exposure time are left as they are.
// @fn 0x00554DF0 eax(ecx)
extern "C" PageEffectValues* PageEffectSettings_t_Ctor_00554DF0(PageEffectValues* self)
{
    self->warpOffset.x = 0.0f;
    self->warpOffset.y = 0.0f;
    self->boldGhostOffset.x = 0.0f;
    self->boldGhostOffset.y = 0.0f;
    self->alphaGhostOffset.x = 0.0f;
    self->alphaGhostOffset.y = 0.0f;
    self->overlaySizeMin = 0.0f;
    self->overlaySizeMax = 0.0f;
    self->overlayTimeMin = 0.0f;
    self->overlayTimeMax = 0.0f;
    for (int32_t i = 0; i < 5; i++) {
        String_t_String_t_005FDA60(&self->overlayTextures[i]);
    }
    return self;
}

// Second half of PageEffectSettings_t_GetInstance, which passes the guard bit (1) in eax:
// constructs the settings on first use and returns them.
// @fn 0x00554E45 eax(eax)
extern "C" PageEffectValues* PageEffectSettings_t_StaticInit_00554E45(uint32_t guardBit)
{
    if (((uint8_t)g_PageEffectSettingsGuard_0075EF0C & (uint8_t)guardBit) == 0) {
        g_PageEffectSettingsGuard_0075EF0C |= guardBit;
        PageEffectSettings_t_Ctor_00554DF0(&g_PageEffectSettings_0075EEB0);
        atexit(StaticDtorPageEffectSettings_006367D0);
    }
    return &g_PageEffectSettings_0075EEB0;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00554F10 eax(ecx,s0:b)
extern "C" StartPageMH* StartPageMH_ScalarDeletingDtor_00554F10(StartPageMH* self, uint8_t flags)
{
    StartPageMH_Dtor_00554E90(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Sets the number of frames in the texture and with it the size of one frame.
// @fn 0x00554F90 void(ecx,s0)
extern "C" void TexAnimator_SetFrameCount_00554F90(TexAnimator* self, uint32_t frameCount)
{
    self->frameCount = frameCount;
    self->frameSize = (float)(1.0 / (double)frameCount);
}

// Texture coordinates of a frame when the frames lie side by side; otherwise does nothing.
// @fn 0x00555270 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void TexAnimator_GetFrameUvHorizontal_00555270(TexAnimator* self, float* u0, float* v0, float* u1, float* v1,
                                                          uint32_t frame, float frameSize)
{
    if (self->direction != kTilesHorizontal) {
        return;
    }
    *u0 = (float)((double)frame * frameSize);
    *u1 = (float)((double)(frame + 1) * frameSize);
    *v0 = 0.0f;
    *v1 = 1.0f;
}

// Texture coordinates of a frame when the frames lie below each other; otherwise does nothing.
// @fn 0x005552D0 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void TexAnimator_GetFrameUvVertical_005552D0(TexAnimator* self, float* u0, float* v0, float* u1, float* v1,
                                                        uint32_t frame, float frameSize)
{
    if (self->direction != kTilesVertical) {
        return;
    }
    *u0 = 0.0f;
    *u1 = 1.0f;
    *v0 = (float)((double)frame * frameSize);
    *v1 = (float)((double)(frame + 1) * frameSize);
}

// Texture coordinates of a frame when the frames lie along the diagonal; otherwise does nothing.
// @fn 0x00555330 void(ecx,s0,s1,s2,s3,s4,s5)
extern "C" void TexAnimator_GetFrameUvDiagonal_00555330(TexAnimator* self, float* u0, float* v0, float* u1, float* v1,
                                                        uint32_t frame, float frameSize)
{
    if (self->direction != kTilesDiagonal) {
        return;
    }
    float start = (float)((double)frame * frameSize);
    float end = (float)((double)(frame + 1) * frameSize);
    *u0 = start;
    *u1 = end;
    *v0 = start;
    *v1 = end;
}

// Goes back to the first frame, shown from now on.
// @fn 0x00556320 void(ecx)
extern "C" void BackgroundAnim_t_Restart_00556320(BackgroundAnim_t* self)
{
    self->currentFrame = 0;
    self->frameStartTime = GetAppTime();
}

// Moves to the next frame. After the last one a looped animation starts over, others stay on it.
// @fn 0x00556340 void(ecx)
extern "C" void BackgroundAnim_t_NextFrame_00556340(BackgroundAnim_t* self)
{
    self->currentFrame++;
    if (self->currentFrame >= self->frameCount) {
        if (self->looped) {
            self->currentFrame = 0;
        } else {
            self->currentFrame--;
        }
    }
}

// Finds an animation by name; null if there is none.
// @fn 0x005563A0 eax(ecx,s0)
extern "C" BackgroundAnim_t* BackgroundAnimManager_t_Find_005563A0(BackgroundAnimManager_t* self, const String_t* name)
{
    for (int32_t i = 0; i < kBackgroundAnimSlots; i++) {
        if (self->anims[i] != nullptr) {
            // The name is the animation's first member; the call only hands the pointer back.
            String_t* animName = (String_t*)ReturnThis_0056ABD0(self->anims[i]);
            if (String_t_Equals_005FDA80(animName, name->text)) {
                return (BackgroundAnim_t*)self->anims[i];
            }
        }
    }
    return nullptr;
}

// Returns the frame to show, first moving on if the current one has been up long enough.
// @fn 0x00556550 eax(ecx)
extern "C" void* BackgroundAnim_t_GetCurrentFrame_00556550(BackgroundAnim_t* self)
{
    uint32_t now = GetAppTime();
    uint32_t elapsed = now - self->frameStartTime;
    float duration = AT(float, self->frames[self->currentFrame], 8);
    if ((double)duration < (double)elapsed) {
        BackgroundAnim_t_NextFrame_00556340(self);
        self->frameStartTime = now;
    }
    return self->frames[self->currentFrame];
}

// Reads one animation from the menu file and adds it. The ten slots are not checked for room.
// @fn 0x005565F0 void(ecx,s0)
extern "C" void BackgroundAnimManager_t_ParseAnim_005565F0(BackgroundAnimManager_t* self, CIniFileHandler* file)
{
    BackgroundAnim_t* anim = (BackgroundAnim_t*)Mem_Alloc_00580ED0(0x40);
    if (anim != nullptr) {
        anim = (BackgroundAnim_t*)BackgroundAnim_t_Ctor_005562F0(anim);
    }
    BackgroundAnim_t_Parse_005563F0(anim, file);
    self->anims[self->count] = anim;
    self->count++;
}

// Returns the one manager, constructed on first use.
// @fn 0x00556630 eax()
extern "C" BackgroundAnimManager_t* BackgroundAnimManager_t_GetInstance_00556630()
{
    if ((g_BackgroundAnimsGuard_0075EF40 & 1) == 0) {
        g_BackgroundAnimsGuard_0075EF40 |= 1;
        BackgroundAnimManager_t_Ctor_00556370(&g_BackgroundAnims_0075EF14);
        atexit(StaticDtorBackgroundAnimManager_006367E0);
    }
    return &g_BackgroundAnims_0075EF14;
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00556C70 eax(ecx,s0:b)
extern "C" neo_ConfirmIngameQuitPage* ConfirmIngameQuitPage_ScalarDeletingDtor_00556C70(neo_ConfirmIngameQuitPage* self,
                                                                                        uint8_t flags)
{
    self->vtable = (void**)vt_neo_ConfirmIngameQuitPage_0066490C;
    Page_Dtor_00563AF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Opens the page with the way back to the in-game menu selected, not the quit item.
// @fn 0x00556CA0 void(ecx,s0,s1)
extern "C" void ConfirmIngameQuitPage_OnEnter_00556CA0(neo_ConfirmIngameQuitPage* self, int32_t active,
                                                       int32_t transition)
{
    (void)active;
    (void)transition;
    String_t itemName;
    String_t_String_t_005FDE50(&itemName, "ingame main");
    Page_SelectItemByName_005647E0(self, &itemName);
    String_t_Dtor_005FDB40(&itemName);
}

// Updates the page as a layered or as a plain one. Despite its name in the class, "layered" is 0
// for a layered page and nonzero for a plain one.
// @fn 0x00556EB0 void(ecx)
extern "C" void ControllerPage_Update_00556EB0(neo_ControllerPage* self)
{
    if (self->layered == 0) {
        LayeredPage_Update_00551FB0(self);
        LayeredPage_IsIdle_00551840(self);  // the answer is not used
    } else {
        Page_Update_00565E10(self);
    }
}

// Starts leaving the page; a plain page only notes the transition. Always returns false.
// @fn 0x00556ED0 al(ecx,s0)
extern "C" bool ControllerPage_StartTransition_00556ED0(neo_ControllerPage* self, int32_t transition)
{
    if (self->layered == 0) {
        LayeredPage_StartTransition_00551530(self, transition);
        NullStub_004E1150();
        return false;
    }
    self->transition = transition;
    NullStub_004E1150();
    return false;
}

// Aligns the page's items and those of the key list in use. With the alternate setup chosen,
// the alternate list first replaces the current one (both then share the same nodes).
// @fn 0x00557090 void(ecx)
extern "C" void ControllerPage_AlignItems_00557090(neo_ControllerPage* self)
{
    PtrList_t* keys = CurrentKeys(self);
    if (GetControllerSetup() != 0) {
        *keys = *AlternateKeys(self);
    }
    Page_AlignItems_005646B0(self);
    keys->cursor = keys->head;
    while (neo_Item* item = (neo_Item*)TakeNext(keys)) {
        Page_AlignItem_005644C0(self, item);
    }
}

// Draws every item of the list with the page's current item effect.
// @fn 0x00557150 void(ecx,s0)
extern "C" void ControllerPage_DrawKeyList_00557150(neo_ControllerPage* self, PtrList_t* keys)
{
    keys->cursor = keys->head;
    while (neo_Item* item = (neo_Item*)TakeNext(keys)) {
        LayeredPage_DrawItemWithEffect_00551730(self, (const uint32_t*)&self->effectMode, item);
    }
}

// Draws the page and the key list of the chosen setup, and switches the controller picture to
// that setup if it is out of date.
// @fn 0x005571B0 void(ecx)
extern "C" void ControllerPage_Render_005571B0(neo_ControllerPage* self)
{
    if (self->layered == 0) {
        LayeredPage_Draw_00552340(self);
    } else {
        Page_Render_005640C0(self);
    }

    int32_t setup = GetControllerSetup();
    ControllerPage_DrawKeyList_00557150(self, setup != 0 ? AlternateKeys(self) : CurrentKeys(self));

    if (self->pictureDirty) {
        const String_t* textureName =
            setup != 0 ? &g_ControllerBTextureName_0075EF44 : &g_ControllerTextureName_0075EF4C;
        String_t_AssignString_005FDD40((String_t*)&((neo_Picture*)self->controllerPicture)->pictureName, textureName);
        ((neo_Picture*)self->controllerPicture)->texture = nullptr;
        self->pictureDirty = false;
    }
}

// Deletes the items of a key list and removes its nodes.
// The original's bug is kept: the cursor has already moved on when its node is removed, so the
// node taken out is the one after the deleted item, whose own item is never deleted, and a list
// with an odd number of items ends in removing a null node.
// @fn 0x00557260 void(s0)
extern "C" void ControllerPage_DeleteList_00557260(PtrList_t* keys)
{
    keys->cursor = keys->head;
    while (neo_Item* item = (neo_Item*)TakeNext(keys)) {
        CallThis<void>(VFUNC(item, SCALAR_DELETING_DTOR), item, 1);
        LinkedList_t_Remove_004EBA80(keys, keys->cursor);
    }
}

// Destroys the page; bit 0 of the flags also frees its memory.
// @fn 0x00557370 eax(ecx,s0:b)
extern "C" neo_ControllerPage* ControllerPage_ScalarDeletingDtor_00557370(neo_ControllerPage* self, uint8_t flags)
{
    ControllerPage_Dtor_00557330(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Updates the page as a layered or as a plain one.
// @fn 0x00557390 void(ecx)
extern "C" void DefaultSettingsPage_Update_00557390(neo_DefaultSettingsPage* self)
{
    if (self->plain == 0) {
        LayeredPage_Update_00551FB0(self);
    } else {
        Page_Update_00565E10(self);
    }
}

// Draws the page as a layered or as a plain one.
// @fn 0x005573B0 void(ecx)
extern "C" void DefaultSettingsPage_Render_005573B0(neo_DefaultSettingsPage* self)
{
    if (self->plain == 0) {
        LayeredPage_Draw_00552340(self);
    } else {
        Page_Render_005640C0(self);
    }
}

// Opens the page with the item that leads back to the settings page selected: the in-game one
// when the game is paused, otherwise the main menu's.
// @fn 0x005573D0 void(ecx,s0,s1)
extern "C" void DefaultSettingsPage_Activate_005573D0(neo_DefaultSettingsPage* self, int32_t active, int32_t transition)
{
    if (self->plain == 0) {
        LayeredPage_OnEnter_00551B90(self, active, transition);
    } else {
        Page_Activate_005648F0(self, (uint8_t)active, transition);
    }

    String_t itemName;
    if (GetFrontendMode_004103A7() == kFrontendInGame && g_Paused_0078949C != 0) {
        String_t_String_t_005FDE50(&itemName, "ingame settings");
    } else {
        String_t_String_t_005FDE50(&itemName, "settings");
    }
    Page_SelectItemByName_005647E0(self, &itemName);
    String_t_Dtor_005FDB40(&itemName);
}
