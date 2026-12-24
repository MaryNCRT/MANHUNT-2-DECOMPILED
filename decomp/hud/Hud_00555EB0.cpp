// HUD: drawing the weapon swapper, the health bars of other characters, the sneak QTE, the execution buttons with their
// glitches, the inventory selector and the ammo counter; creating all HUD items and placing them.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAmmoWeapon.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CWeaponCollectable.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InvStatusLayout_t.h"
#include "mh2/classes/InventorySlot_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"
#include "mh2/classes/WeaponSwapper.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"
#include "mh2/classes/neo_ContextButtonDisplay.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_ExecutionFrame.h"
#include "mh2/classes/neo_HealthBar.h"
#include "mh2/classes/neo_HudItem.h"
#include "mh2/classes/neo_InvStatus.h"
#include "mh2/classes/neo_InventorySelector.h"
#include "mh2/classes/neo_PlayerHealthBar.h"
#include "mh2/classes/neo_PlayerStaminaBar.h"
#include "mh2/classes/neo_QuickTimeButtonsDisplay.h"
#include "mh2/classes/neo_Radar.h"

typedef uint16_t wchar16;

enum {
    kWeaponTypeFists = 0x10,
    kNumInventorySlots = 5,
    kNumCirclePoints = 50,
    kTextFont = 1,

    kBlendSrcAlpha = 5,
    kBlendInvSrcAlpha = 6,

    kTextEffectNone = 0,
    kTextEffectOutline = 2,

    // WeaponSwapper::state
    kSwapperIdle = 0,
    kSwapperScaleIn = 1,
    kSwapperScaleOut = 2,
    kSwapperWait = 3,
    kSwapperSwivel = 4,

    // GetHealthBarState, index of the colours
    kHealthBarAlert = 1,
    kHealthBarHiding = 2,

    kTextAlignNone = 2,  // neo_HudItem::textAlign: no text (?)

    // neo_ExecutionBox::animState
    kBoxFullSize = 0,
    kBoxMoving = 1,
    kBoxAtTarget = 2,
    kBoxFading = 3,
    kBoxRestartFade = 5,
    kBoxHidden = 6,

    kSelectorHidden = 0,  // neo_InventorySelector::state

    // Index in HudManager_t::activeItems, also neo_HudItem::type.
    kItemInvStatus = 1,
    kItemRadar = 2,
    kItemPlayerHealthBar = 3,
    kItemHealthBar1 = 5,
    kItemHealthBar2 = 6,
    kItemContextButton = 8,
    kItemQuickTimeButtons = 9,
    kItemInventorySelector = 10,
    kItemWeaponSwapper = 11,
    kItemExecutionFrame = 12,
};

struct HealthBarColours {
    int32_t background[4];
    int32_t foreground[4];
    int32_t border[4];
};
MH2_SIZE(HealthBarColours, 0x30);

extern "C" {
float RandomFloat_00401040();
void CIm_t_SetSkipOffscreenTest_004203D6(bool skip);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font);
void ExecutionBox_StopFade_00434C1D(neo_ExecutionBox* self);
WeaponSlotColours_t* WeaponSlotColours_t_GetInstance_00434CC0();
int32_t CCollectable_GetType_00526960(CCollectable* self);
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style,
                        bool scaleForLanguage);
uint8_t WeaponSwap_IsActive_0054C0C0();
void WeaponSwap_SetShown_0054C0D0(uint8_t shown);
uint8_t WeaponSwap_IsShown_0054C0E0();
void WeaponSwap_GetWeapons_0054C110(uint8_t* first, uint8_t* second);
word_t WeaponSwap_GetSlot_0054C140();
Texture_t* GetWeaponIcon_0054C150(int32_t collectableType, int32_t showName);
word_t InvStatus_GetSelectedInventorySlot_0054C1A0();
void* InvStatusLayout_t_GetAmmoTextRect_00550730(InvStatusLayout_t* self);
void* InvStatusLayout_t_GetAmmoSpacing_00550740(InvStatusLayout_t* self);
void WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t* self, uint8_t* colour, word_t slot);
void WeaponSwapper_SetLayout_005553E0(WeaponSwapper* self, WeaponSwapperLayout_t* layout);
void WeaponSwapper_LoadNubTexture_00555400(WeaponSwapper* self);
void WeaponSwapper_DrawWait_00555470(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                     int32_t rectIndex);
void WeaponSwapper_UpdateNubAlpha_00555720(WeaponSwapper* self);
void* WeaponSwapper_Ctor_005557D0(WeaponSwapper* self);
void WeaponSwapper_DrawScaleIn_00555850(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                        int32_t rectIndex);
void WeaponSwapper_DrawScaleOut_005559D0(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                         int32_t rectIndex);
void WeaponSwapper_DrawSwivel_00555B60(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                       int32_t rectIndex);
void* HealthBar_Ctor_00556660(neo_HealthBar* self, float x, float y, float width, float height, word_t red,
                              word_t green, word_t blue);
int32_t GetHealthBarState_00556780();
void* PlayerHealthBar_Ctor_00556BA0(neo_PlayerHealthBar* self, float x, float y, float width, float height, word_t red,
                                    word_t green, word_t blue);
void* PlayerStaminaBar_Ctor_00556C00(neo_PlayerStaminaBar* self, float x, float y, float width, float height,
                                     word_t red, word_t green, word_t blue);
void* ContextButtonDisplay_Ctor_00556CD0(neo_ContextButtonDisplay* self);
void* QuickTimeButtonsDisplay_Ctor_00556E30(neo_QuickTimeButtonsDisplay* self);
void ExecutionBox_AdvanceFrame_005575E0(neo_ExecutionBox* self);
void ExecutionBox_ResetToFullSize_00557620(neo_ExecutionBox* self);
void ExecutionBox_UpdateFade_005576A0(neo_ExecutionBox* self);
void ExecutionBox_Hide_00557700(neo_ExecutionBox* self);
void ExecutionBox_UpdateMoveToTarget_00557950(neo_ExecutionBox* self);
neo_ExecutionFrame* ExecutionFrame_Ctor_00557FD0(neo_ExecutionFrame* self, float x, float y, float width, float height,
                                                 int32_t red, int32_t green, int32_t blue);
void ExecutionFrame_LayoutBoxes_00558100(neo_ExecutionFrame* self, float x, float y, float width, float height);
void HudManager_t_ClearActiveItems_00559F00(HudManager_t* self);
void HudItem_SetRect_0055ACA0(neo_HudItem* self, float x, float y, float width, float height);
void HudItem_SetTextLayout_0055AD30(neo_HudItem* self, word_t align, float x, float y);
bool HudItem_ShouldDraw_0055AD50(neo_HudItem* self);
uint8_t* InventorySlot_t_AddGlow_0055AF60(InventorySlot_t* self, uint8_t* out, uint32_t colour);
neo_InventorySelector* InventorySelector_Ctor_0055AFF0(neo_InventorySelector* self);
void InventorySelector_UpdateSlots_0055B0F0(neo_InventorySelector* self);
int32_t InventorySelector_UsesDefaultIconRect_0055B610(int32_t weaponType);
neo_InvStatus* InvStatus_Ctor_0055B6E0(neo_InvStatus* self, float x, float y, float width, float height);
bool InvStatus_IsSelectedWeaponGun_0055B7C0();
void InvStatus_GetSelectedSlotColour_0055B800(int32_t* red, int32_t* green, int32_t* blue, int32_t* alpha);
void InvStatus_DrawWeaponIcon_0055B890(neo_InvStatus* self);
void* Radar_Ctor_00565FE0(neo_Radar* self, float x, float y, float width, float height, word_t red, word_t green,
                          word_t blue);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high);
void* Mem_Alloc_00580ED0(uint32_t size);
void QteGame_t_DrawRing_00596D10(QteGame_t* self, const Vec2* centre, float innerRadius, float outerRadius,
                                 uint32_t innerColour, uint32_t outerColour);
int32_t CIm_t_DrawTriangle2D_006089A0(float x1, float y1, float x2, float y2, float x3, float y3, float u1, float v1,
                                      float u2, float v2, float u3, float v3, int32_t r1, int32_t g1, int32_t b1,
                                      int32_t a1, int32_t r2, int32_t g2, int32_t b2, int32_t a2, int32_t r3,
                                      int32_t g3, int32_t b3, int32_t a3);
void CIm_t_Flush2DDefault_00608990();
word_t SetBlendFunc_00609480(word_t source, word_t dest);
void PushBlendState_006094C0();
word_t PopBlendState_006094F0();
void CIm_t_BeginTriangles2D_006099A0(void* texture);
void CIm_t_DrawRectOutline_0060B030(float x, float y, float width, float height, int32_t red, int32_t green,
                                    int32_t blue, int32_t alpha, int32_t thickness, bool adjustForAspect);

extern float g_HealthBarFlashPeriod_006A5DEC;            // seconds
extern float g_HealthBarFlashPart_006A5DF0;              // part of the period that shows the alert colours
extern HealthBarColours g_HealthBarColours_006A5DF8[3];  // normal, alert, hiding

// Glitches of the execution buttons.
extern float g_GlitchAlphaScale_006A5FA0;
extern float g_GlitchShakeBlend_006A6008;   // part of the new shake offset taken each frame
extern float g_GlitchShakeMaxX_006A600C;
extern float g_GlitchShakeMaxY_006A6010;
extern float g_GlitchShakeChance_006A6014;  // new offset when a random number up to 100 is above this
extern float g_GlitchGhost2Y_006A6018;
extern float g_GlitchGhost2X_006A601C;
extern float g_GlitchGhost3Y_006A6020;
extern float g_GlitchGhost3X_006A6024;
extern float g_GlitchMaxPause_006A6028;     // seconds
extern float g_GlitchGhostX_0075EF54;       // offset of the ghost image
extern float g_GlitchGhostY_0075EF58;
extern float g_GlitchShakeX_0075EF5C;
extern float g_GlitchShakeY_0075EF60;
extern float g_GlitchShakeTargetX_0075EF64;
extern float g_GlitchShakeTargetY_0075EF68;

extern float g_QteCursorRingWidth_006CFC44;
extern float g_QteInnerGlowWidth_006CFC48;  // part of the radius
extern float g_QteRingWidth_006CFC4C;
extern int32_t g_QteShadeAlpha_006CFC50;
extern int32_t g_QteShadeRed_0076DFC0;
extern int32_t g_QteShadeGreen_0076DFC4;
extern int32_t g_QteShadeBlue_0076DFC8;
extern QteGame_t g_QteGame_0076DFD0;

extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_FrameTime_006ECE68;  // seconds
extern float g_AspectScale_0075A944;
extern int32_t g_TextEffect_0075B690;
extern float g_TextEffectOffsetX_0075B694;
extern float g_TextEffectOffsetY_0075B698;

// Textures inside the texture manager.
extern void* g_Button6B_0075C0C0;
extern void* g_Button9B_0075C0C8;
extern void* g_WiiMovesTexture_0075C0E8;         // hud/wii_moves, replaces the button while the box is full size
extern void* g_GlitchNoise_0075C128[3];          // hud/wii_tv_noise1 to 3
extern void* g_GlitchNoiseWide_0075C134[3];      // hud/wii_wide_tv_noise1 to 3

extern int32_t g_SelectedSlot_0075CF38;

// Positions from the HUD file: x, y, width, height.
extern float g_InventoryStatusRect_0075EF80[4];
extern float g_RadarRect_0075EF90[4];
extern float g_PlayerHealthBarRect_0075EFA0[4];
extern float g_LeftHealthBarRect_0075EFC0[4];
extern float g_RightHealthBarRect_0075EFD0[4];
extern float g_ContextButtonRect_0075EFF0[4];
extern float g_QuickTimeButtonsRect_0075F000[4];
extern float g_InventorySelectorRect_0075F010[4];
extern float g_WeaponSwapperRect_0075F020[4];
extern float g_ExecutionFrameRect_0075F030[4];
extern float g_LeftHealthBarNameX_0075F040;
extern float g_LeftHealthBarNameY_0075F044;
extern float g_RightHealthBarNameX_0075F048;
extern float g_RightHealthBarNameY_0075F04C;
extern InvStatusLayout_t* g_InvStatusLayout_0075F050;
extern WeaponSwapperLayout_t* g_WeaponSwapperLayout_0075F054;

extern float g_IconScale_0075F0C8;  // texture pixels to screen
extern CText g_GlobalText_0075FC9C;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
}
// @abi 0x00401040 st0()
// @abi 0x004203D6 void(s0:b)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00434C1D void(ecx)
// @abi 0x00434CC0 eax()
// @abi 0x00526960 eax(ecx)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x0054C0C0 al()
// @abi 0x0054C0D0 void(s0:b)
// @abi 0x0054C0E0 al()
// @abi 0x0054C110 void(s0,s1)
// @abi 0x0054C140 eax()
// @abi 0x0054C150 eax(s0,s1)
// @abi 0x0054C1A0 eax()
// @abi 0x00550730 eax(ecx)
// @abi 0x00550740 eax(ecx)
// @abi 0x005553D0 void(ecx,s0,s1)
// @abi 0x005553E0 void(ecx,s0)
// @abi 0x00555400 void(ecx)
// @abi 0x00555470 void(ecx,s0,s1,s2,s3)
// @abi 0x00555720 void(ecx)
// @abi 0x005557D0 eax(ecx)
// @abi 0x00555850 void(ecx,s0,s1,s2,s3)
// @abi 0x005559D0 void(ecx,s0,s1,s2,s3)
// @abi 0x00555B60 void(ecx,s0,s1,s2,s3)
// @abi 0x00556660 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00556780 eax()
// @abi 0x00556BA0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00556C00 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00556CD0 eax(ecx)
// @abi 0x00556E30 eax(ecx)
// @abi 0x005575E0 void(ecx)
// @abi 0x00557620 void(ecx)
// @abi 0x005576A0 void(ecx)
// @abi 0x00557700 void(ecx)
// @abi 0x00557950 void(ecx)
// @abi 0x00557FD0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x00558100 void(ecx,s0,s1,s2,s3)
// @abi 0x00559F00 void(ecx)
// @abi 0x0055ACA0 void(ecx,s0,s1,s2,s3)
// @abi 0x0055AD30 void(ecx,s0,s1,s2)
// @abi 0x0055AD50 al(ecx)
// @abi 0x0055AF60 eax(ecx,s0,s1)
// @abi 0x0055AFF0 eax(ecx)
// @abi 0x0055B0F0 void(ecx)
// @abi 0x0055B610 eax(s0)
// @abi 0x0055B6E0 eax(ecx,s0,s1,s2,s3)
// @abi 0x0055B7C0 al()
// @abi 0x0055B800 void(s0,s1,s2,s3)
// @abi 0x0055B890 void(ecx)
// @abi 0x00565FE0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0057DBB0 eax(s0,s1)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00596D10 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x006089A0 eax(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12,s13,s14,s15,s16,s17,s18,s19,s20,s21,s22,s23)
// @abi 0x00608990 void()
// @abi 0x00609480 eax(s0,s1)
// @abi 0x006094C0 void()
// @abi 0x006094F0 eax()
// @abi 0x006099A0 void(s0)
// @abi 0x0060B030 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b)

static void* PlayerInventoryItem(int32_t slot)
{
    return ((CInventory*)g_Player_00789490->inventory)->slots[slot];
}

// Never 0, so that timers always move on.
static float FrameTimeStep()
{
    float step = g_FrameTime_006ECE68;
    return step > 0.0f ? step : 0.0001f;
}

// ---- Weapon swapper -----------------------------------------------------------------------------

// Draws the two weapons that share an inventory slot, and moves the animation between them on.
// @fn 0x00555EB0 void(ecx)
extern "C" void WeaponSwapper_Draw_00555EB0(WeaponSwapper* self)
{
    if (!self->animating && !WeaponSwap_IsActive_0054C0C0()) {
        self->resetTime = true;
        if (self->state != kSwapperWait) {
            self->currentWeapon = 0;
            self->nextWeapon = 0;
            self->animating = false;
            self->state = kSwapperIdle;
            WeaponSwap_SetShown_0054C0D0(0);
            return;
        }
        self->state = kSwapperScaleOut;
        self->animating = true;
    }

    WeaponSwapper_LoadNubTexture_00555400(self);
    CCollectable* held = (CCollectable*)PlayerInventoryItem(g_SelectedSlot_0075CF38);
    int32_t heldType = held != nullptr ? CCollectable_GetType_00526960(held) : 0;

    if (self->slot != (int32_t)WeaponSwap_GetSlot_0054C140()) {
        self->currentWeapon = 0;
        self->nextWeapon = 0;
    }
    uint32_t slot = (uint32_t)WeaponSwap_GetSlot_0054C140();
    self->slot = (int32_t)WeaponSwap_GetSlot_0054C140();

    word_t firstWord, secondWord;  // the function writes whole words
    WeaponSwap_GetWeapons_0054C110((uint8_t*)&firstWord, (uint8_t*)&secondWord);
    int32_t first = (int32_t)firstWord;
    int32_t second = (int32_t)secondWord;
    if (self->currentWeapon == 0) {
        self->currentWeapon = first;
    }
    if (self->nextWeapon == 0) {
        self->nextWeapon = second;
    }
    if (self->currentWeapon == first && self->nextWeapon != second) {
        self->nextWeapon = second;
    }

    if (heldType != 0 && heldType != kWeaponTypeFists && heldType != first && heldType != second) {
        // The player holds a weapon of another slot.
        if (self->leftBank == 0 && WeaponSwap_IsShown_0054C0E0()) {
            WeaponSwap_SetShown_0054C0D0(0);
        }
        self->leftBank = 1;
    } else {
        self->leftBank = 0;
        if (self->state != kSwapperScaleOut) {
            WeaponSwap_SetShown_0054C0D0(1);
            if (self->state == kSwapperIdle) {
                self->state = kSwapperScaleIn;
            }
        }
    }

    if (!self->animating && self->state != kSwapperWait) {
        self->state = kSwapperScaleIn;
        self->animating = true;
    }
    if (self->currentWeapon == second && self->nextWeapon == first && !self->animating) {
        self->state = kSwapperSwivel;
        self->animating = true;
    }

    int32_t rectIndex = InventorySelector_UsesDefaultIconRect_0055B610(self->currentWeapon);
    void* texture = GetWeaponIcon_0054C150(self->currentWeapon, 0);
    void* nextTexture = GetWeaponIcon_0054C150(self->nextWeapon, 0);

    int32_t colourIndex = 0;
    switch (slot) {
    case 0:
    case 1: colourIndex = 1; break;
    case 2: colourIndex = 2; break;
    case 3: colourIndex = 3; break;
    case 4: colourIndex = 4; break;
    }
    word_t colourWord;  // the function writes a whole word
    WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t_GetInstance_00434CC0(), (uint8_t*)&colourWord,
                                           (word_t)colourIndex);
    uint32_t colour = (uint32_t)colourWord;
    WeaponSwapper_UpdateNubAlpha_00555720(self);

    switch (self->state) {
    case kSwapperScaleIn:
        WeaponSwapper_DrawScaleIn_00555850(self, texture, nextTexture, colour, rectIndex);
        break;
    case kSwapperScaleOut:
        WeaponSwapper_DrawScaleOut_005559D0(self, texture, nextTexture, colour, rectIndex);
        break;
    case kSwapperWait:
        WeaponSwapper_DrawWait_00555470(self, texture, nextTexture, colour, rectIndex);
        break;
    case kSwapperSwivel:
        WeaponSwapper_DrawSwivel_00555B60(self, texture, nextTexture, colour, rectIndex);
        break;
    }

    if (self->resetTime) {
        self->animTime = 0.0f;
        self->resetTime = false;
    }
    if (self->animating) {
        self->animTime = (float)((double)self->animTime + FrameTimeStep());
    }
}

// ---- Health bar ---------------------------------------------------------------------------------

// Draws the health of the bar's entity and its name. The bar flashes while the state is "alert".
// @fn 0x005567B0 void(ecx)
extern "C" void HealthBar_Draw_005567B0(neo_HealthBar* self)
{
    if (!HudItem_ShouldDraw_0055AD50(self)) {
        return;
    }
    if (self->entity == nullptr || ((CEntity*)self->entity)->typeData == nullptr) {
        return;
    }

    int32_t state = GetHealthBarState_00556780();
    const HealthBarColours* colours;
    if (state == kHealthBarAlert) {
        uint32_t deltaMs = g_FrameDeltaMs_006ECE5C;
        if (deltaMs == 0) {
            deltaMs = 1;
        }
        // (?) milliseconds are divided by 30, so the timer runs in units of 30 ms
        float timer = (float)((double)deltaMs / 30.0 + self->flashTimer);
        self->flashTimer = timer;
        if ((double)g_HealthBarFlashPeriod_006A5DEC * g_HealthBarFlashPart_006A5DF0 < timer ||
            g_Paused_0078949C != 0 || g_Unknown_0076E5B3) {
            colours = &g_HealthBarColours_006A5DF8[0];
            if (g_HealthBarFlashPeriod_006A5DEC < timer) {
                self->flashTimer = 0.0f;
            }
        } else {
            colours = &g_HealthBarColours_006A5DF8[kHealthBarAlert];
        }
    } else {
        self->flashTimer = 0.0f;
        colours = &g_HealthBarColours_006A5DF8[state];
    }
    const int32_t* background = colours->background;
    const int32_t* foreground = colours->foreground;

    // Only the size is wanted here.
    float unusedX = 0.0f;
    float unusedY = 0.0f;
    float width = self->width;
    float height = self->height;
    AdjustRectForAspect_0053F5F0(&unusedX, &unusedY, &width, &height, false, false);
    CIm_t_DrawSprite_0042041B(self->x, self->y, width, height, background[0], background[1], background[2],
                              background[3], nullptr, false, 0, 0);

    const CEntity* entity = (const CEntity*)self->entity;
    uint32_t hitPoints = (uint32_t)((const CTypeData*)entity->typeData)->hitPoints;
    float percent = (float)((double)entity->health * 100.0 / (double)hitPoints);
    if (percent > 0.0f) {
        if (percent < 1.0f) {
            percent = 1.0f;
        }
        percent = (float)((double)percent + 3.0);
        if (percent > 100.0f) {
            percent = 100.0f;
        }
        float filled = (float)(((double)height - 0.0005319148767739534) * percent / 100.0);
        float top = (float)((double)height - filled + self->y);
        CIm_t_DrawSprite_0042041B(self->x, top, width, filled, foreground[0], foreground[1], foreground[2],
                                  foreground[3], nullptr, false, 0, 0);
    }

    const int32_t* border = g_HealthBarColours_006A5DF8[state].border;
    CIm_t_DrawRectOutline_0060B030(self->x, self->y, width, height, border[0], border[1], border[2], border[3], 1,
                                   false);

    if (self->textAlign != kTextAlignNone) {
        // The name, with a shadow just below it.
        SetTextColour_0053F490(0, 0, 0, 255);
        Print8__0042942B(self->text, (float)((double)self->textX + self->textOffsetX + 0.0020000000949949026),
                         self->textY, self->textScale, self->textScaleY, 0.0f, kTextFont);
        SetTextColour_0053F490(200, 200, 200, 255);
        Print8__0042942B(self->text, (float)((double)self->textX + self->textOffsetX), self->textY, self->textScale,
                         self->textScaleY, 0.0f, kTextFont);
    }
}

// ---- Sneak QTE ----------------------------------------------------------------------------------

static void DrawShadeTriangle(float x1, float y1, float x2, float y2, float x3, float y3)
{
    int32_t red = g_QteShadeRed_0076DFC0;
    int32_t green = g_QteShadeGreen_0076DFC4;
    int32_t blue = g_QteShadeBlue_0076DFC8;
    int32_t alpha = g_QteShadeAlpha_006CFC50;
    CIm_t_DrawTriangle2D_006089A0(x1, y1, x2, y2, x3, y3,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha,
                                  red, green, blue, alpha);
}

// Darkens the screen and draws the target circle, the cursor and the blinking text.
// (00596FB0, which the original jumps to from the function below.)
static void DrawQteGame(QteGame_t* game)
{
    CIm_t_SetSkipOffscreenTest_004203D6(true);
    CIm_t_BeginTriangles2D_006099A0(nullptr);
    DrawShadeTriangle(-1.0f, -1.0f, -1.0f, 1.0f, 1.0f, -1.0f);
    DrawShadeTriangle(1.0f, -1.0f, 1.0f, 1.0f, -1.0f, 1.0f);
    CIm_t_Flush2DDefault_00608990();

    // The target circle: a solid ring that fades out to both sides. Colours are 0xAABBGGRR.
    const Vec2* target = (const Vec2*)&game->targetX;
    uint32_t colour = AT(uint32_t, game, 0x3D);
    uint32_t transparent = colour & 0x00FFFFFF;
    QteGame_t_DrawRing_00596D10(game, target, game->radius, (float)((double)game->radius + g_QteRingWidth_006CFC4C),
                                colour, colour);
    float radius = game->radius;
    QteGame_t_DrawRing_00596D10(game, target, (float)(radius - (double)g_QteInnerGlowWidth_006CFC48 * radius), radius,
                                transparent, AT(uint32_t, game, 0x3D));
    QteGame_t_DrawRing_00596D10(
        game, target, (float)((double)g_QteRingWidth_006CFC4C + game->radius),
        (float)(((double)g_QteInnerGlowWidth_006CFC48 + 1.0) * game->radius + g_QteRingWidth_006CFC4C),
        AT(uint32_t, game, 0x3D), transparent);

    if (game->state != 5 && game->state != 4) {
        // The cursor: a disc with a soft edge.
        const Vec2* cursor = (const Vec2*)&game->cursorX;
        QteGame_t_DrawRing_00596D10(game, cursor, game->cursorRadius,
                                    (float)((double)game->cursorRadius + g_QteCursorRingWidth_006CFC44),
                                    AT(uint32_t, game, 0x3D), transparent);
        CIm_t_BeginTriangles2D_006099A0(nullptr);
        const Vec2* points = (const Vec2*)game->circlePoints;
        for (int32_t i = 0; i < kNumCirclePoints; i++) {
            const Vec2* point = &points[i];
            const Vec2* next = &points[i + 1 == kNumCirclePoints ? 0 : i + 1];
            float cursorRadius = game->cursorRadius;
            if (cursorRadius <= 0.0f) {
                continue;
            }
            Vec2 offset = {point->x * cursorRadius, point->y * cursorRadius};
            Vec2 nextOffset = {next->x * cursorRadius, next->y * cursorRadius};
            Vec2 edge = {offset.x + cursor->x, cursor->y + offset.y};
            Vec2 nextEdge = {cursor->x + nextOffset.x, cursor->y + nextOffset.y};
            int32_t red = AT(uint8_t, game, 0x3D);
            int32_t green = AT(uint8_t, game, 0x3E);
            int32_t blue = AT(uint8_t, game, 0x3F);
            int32_t alpha = AT(uint8_t, game, 0x40);
            CIm_t_DrawTriangle2D_006089A0(edge.x, edge.y, nextEdge.x, nextEdge.y, cursor->x, cursor->y,
                                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          red, green, blue, alpha,
                                          red, green, blue, alpha,
                                          red, green, blue, alpha);
        }
        CIm_t_Flush2DDefault_00608990();
    }
    CIm_t_SetSkipOffscreenTest_004203D6(false);

    if (AT(float, game, 0x30) > 0.0f) {  // pulse
        wchar16* text = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "QTMGO", nullptr);
        SetTextColour_0053F490(255, 255, 255, (word_t)(int32_t)((double)AT(float, game, 0x30) * 255.0));
        float width = GetTextWidth_00543F30(text, 1.0f, kTextFont, false);
        PrintText_00544180(text, (float)(AT(float, game, 0x34) - (double)width * 0.5), AT(float, game, 0x38), 1.0f,
                           1.0f, 0.0f, kTextFont, false);
    }
}

// Draws the sneak QTE while the player is in one and its delay is over.
// @fn 0x00556E70 void(ecx)
extern "C" void QuickTimeButtonsDisplay_Draw_00556E70(neo_QuickTimeButtonsDisplay* self)
{
    if (!HudItem_ShouldDraw_0055AD50((neo_HudItem*)self)) {
        return;
    }
    if (g_Player_00789490->qteActive && g_Player_00789490->qteTimeLeft <= 0.0f) {
        DrawQteGame(&g_QteGame_0076DFD0);
    }
}

// ---- Execution buttons --------------------------------------------------------------------------

// Draws a texture over the box, shaken by the glitch; the ghost image is displaced as well.
static void DrawBoxTexture(const neo_ExecutionBox* self, void* texture, float width, int32_t red, int32_t green,
                           int32_t blue, int32_t alpha, bool ghost)
{
    // The original adds the shake in x to y too; the one in y (0075EF60) is never used.
    double x = (double)self->offsetX + self->x;
    double y = (double)AT(float, self, 0xA8) + self->y;
    if (ghost) {
        x += g_GlitchGhostX_0075EF54;
        y += g_GlitchGhostY_0075EF58;
    }
    CIm_t_DrawSprite_0042041B((float)(x + g_GlitchShakeX_0075EF5C), (float)(y + g_GlitchShakeX_0075EF5C), width,
                              self->currentHeight, red, green, blue, alpha, texture, true, 0, 0);
}

// Moves a button of the execution on and draws it, with noise over it and a ghost image next to it.
// @fn 0x00557A80 void(ecx)
extern "C" void ExecutionBox_Render_00557A80(neo_ExecutionBox* self)
{
    if (!HudItem_ShouldDraw_0055AD50(self)) {
        return;
    }
    ExecutionBox_AdvanceFrame_005575E0(self);
    switch (self->animState) {
    case kBoxFullSize:
        ExecutionBox_ResetToFullSize_00557620(self);
        break;
    case kBoxMoving:
        ExecutionBox_UpdateMoveToTarget_00557950(self);
        break;
    case kBoxAtTarget:
        ExecutionBox_StopFade_00434C1D(self);
        break;
    case kBoxFading:
        ExecutionBox_UpdateFade_005576A0(self);
        break;
    case kBoxRestartFade:
        ExecutionBox_StopFade_00434C1D(self);
        self->state = 7;
        self->animState = kBoxFading;
        break;
    case kBoxHidden:
        ExecutionBox_Hide_00557700(self);
        break;
    }

    void* texture = self->frameTextures[self->frame];
    if (self->animState == kBoxFullSize) {
        texture = g_WiiMovesTexture_0075C0E8;
    }

    // Textures that are not square are drawn at double width.
    float width = self->currentWidth;
    bool wide = false;
    if (texture != nullptr) {
        const Texture_t* size = (const Texture_t*)texture;
        if ((uint32_t)size->height / (uint32_t)size->width != 1) {
            wide = true;
            width = width + width;
        }
    }

    int32_t noiseIndex = RandomIntInRange_0057DBB0(0, 2);
    void* noise = wide ? g_GlitchNoiseWide_0075C134[noiseIndex] : g_GlitchNoise_0075C128[noiseIndex];
    uint32_t noiseAlpha = (uint32_t)RandomIntInRange_0057DBB0(100, 255);

    // The ghost image. The second pictures of two buttons go in white over the first picture.
    int32_t ghostAlpha = (int32_t)(int64_t)((double)self->alpha * g_GlitchAlphaScale_006A5FA0);
    if (texture == g_Button6B_0075C0C0 || texture == g_Button9B_0075C0C8) {
        DrawBoxTexture(self, self->frameTextures[0], width, self->innerRed, self->innerGreen, self->innerBlue,
                       ghostAlpha, true);
        ghostAlpha = (int32_t)(int64_t)((double)self->alpha * g_GlitchAlphaScale_006A5FA0);
        DrawBoxTexture(self, texture, width, 255, 255, 255, ghostAlpha, true);
    } else {
        DrawBoxTexture(self, texture, width, self->innerRed, self->innerGreen, self->innerBlue, ghostAlpha, true);
    }
    DrawBoxTexture(self, noise, width, self->innerRed, self->innerGreen, self->innerBlue,
                   (int32_t)(int64_t)((double)noiseAlpha * g_GlitchAlphaScale_006A5FA0), true);

    if (self->animState == kBoxFullSize) {
        return;
    }
    if (texture == g_Button6B_0075C0C0 || texture == g_Button9B_0075C0C8) {
        DrawBoxTexture(self, self->frameTextures[0], width, self->innerRed, self->innerGreen, self->innerBlue,
                       self->alpha, false);
        DrawBoxTexture(self, texture, width, 255, 255, 255, self->alpha, false);
    } else {
        DrawBoxTexture(self, texture, width, self->innerRed, self->innerGreen, self->innerBlue, self->alpha, false);
    }
    DrawBoxTexture(self, noise, width, self->innerRed, self->innerGreen, self->innerBlue, (int32_t)noiseAlpha, false);
}

static float RandomUpTo(float high)
{
    double random = RandomFloat_00401040();
    return (float)(random * ((double)high - 0.0) + 0.0);
}

// Chooses a new kind of glitch for the execution buttons when the time of the last one is over, and moves the shake
// towards a target that changes at random.
// @fn 0x005581A0 void(ecx)
extern "C" void ExecutionFrame_UpdateGlitch_005581A0(neo_ExecutionFrame* self)
{
    float timer = (float)((double)self->glitchTimer - FrameTimeStep());
    self->glitchTimer = timer;
    if (timer < 0.0f) {
        // Each higher range replaces what the lower ones set.
        float choice = RandomUpTo(100.0f);
        if (choice >= 0.0f) {
            self->glitchMode = 0;
            self->glitchTimer = RandomUpTo(g_GlitchMaxPause_006A6028);
            g_GlitchAlphaScale_006A5FA0 = 1.0f;
            g_GlitchGhostX_0075EF54 = 0.0f;
            g_GlitchGhostY_0075EF58 = 0.0f;
        }
        if (choice > 30.0f) {
            self->glitchTimer = 0.05f;
            self->glitchMode = 3;
            g_GlitchAlphaScale_006A5FA0 = 0.2f;
            g_GlitchGhostX_0075EF54 = g_GlitchGhost3X_006A6024;
            g_GlitchGhostY_0075EF58 = g_GlitchGhost3Y_006A6020;
        }
        if (choice > 50.0f) {
            self->glitchMode = 2;
            self->glitchTimer = 0.05f;
            g_GlitchAlphaScale_006A5FA0 = 1.0f;
            g_GlitchGhostX_0075EF54 = g_GlitchGhost2X_006A601C;
            g_GlitchGhostY_0075EF58 = g_GlitchGhost2Y_006A6018;
        }
        if (choice > 80.0f) {
            self->glitchTimer = 0.05f;
            self->glitchMode = 1;
            g_GlitchAlphaScale_006A5FA0 = 0.5f;
            g_GlitchGhostX_0075EF54 = 0.0115f;
            g_GlitchGhostY_0075EF58 = 0.002f;
        }
    }

    if (g_GlitchShakeChance_006A6014 < RandomUpTo(100.0f)) {
        float targetY = RandomUpTo(g_GlitchShakeMaxY_006A6010);
        g_GlitchShakeTargetX_0075EF64 = RandomUpTo(g_GlitchShakeMaxX_006A600C);
        g_GlitchShakeTargetY_0075EF68 = targetY;
    }

    float blend = g_GlitchShakeBlend_006A6008;
    float keep = (float)(1.0 - blend);
    float oldX = g_GlitchShakeX_0075EF5C * keep;
    float oldY = keep * g_GlitchShakeY_0075EF60;
    float newX = g_GlitchShakeTargetX_0075EF64 * blend;
    float newY = blend * g_GlitchShakeTargetY_0075EF68;
    g_GlitchShakeX_0075EF5C = newX + oldX;
    g_GlitchShakeY_0075EF60 = newY + oldY;
}

// ---- HUD manager --------------------------------------------------------------------------------

static neo_HealthBar* CreateHealthBar()
{
    void* memory = Mem_Alloc_00580ED0(sizeof(neo_HealthBar));
    if (memory == nullptr) {
        return nullptr;
    }
    return (neo_HealthBar*)HealthBar_Ctor_00556660((neo_HealthBar*)memory, 0.0f, 0.0f, 0.0f, 0.0f, 83, 110, 42);
}

// Allocates all items of the HUD. Their positions come later, from ApplyLayout.
// @fn 0x00559640 void(ecx)
extern "C" void HudManager_t_CreateItems_00559640(HudManager_t* self)
{
    self->unusedItem = nullptr;

    void* memory = Mem_Alloc_00580ED0(sizeof(neo_PlayerHealthBar));
    self->playerHealthBar =
        memory != nullptr
            ? PlayerHealthBar_Ctor_00556BA0((neo_PlayerHealthBar*)memory, 0.0f, 0.0f, 0.0f, 0.0f, 255, 255, 255)
            : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_PlayerStaminaBar));
    self->playerStaminaBar =
        memory != nullptr
            ? PlayerStaminaBar_Ctor_00556C00((neo_PlayerStaminaBar*)memory, 0.0f, 0.0f, 0.0f, 0.0f, 162, 150, 101)
            : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_Radar));
    self->radar = memory != nullptr
                      ? Radar_Ctor_00565FE0((neo_Radar*)memory, 0.0f, 0.0f, 0.0f, 0.0f, 162, 150, 101)
                      : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_InvStatus));
    self->invStatus =
        memory != nullptr ? InvStatus_Ctor_0055B6E0((neo_InvStatus*)memory, 0.0f, 0.0f, 0.0f, 0.0f) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_ContextButtonDisplay));
    self->contextButtonDisplay =
        memory != nullptr ? ContextButtonDisplay_Ctor_00556CD0((neo_ContextButtonDisplay*)memory) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_QuickTimeButtonsDisplay));
    self->quickTimeButtonsDisplay =
        memory != nullptr ? QuickTimeButtonsDisplay_Ctor_00556E30((neo_QuickTimeButtonsDisplay*)memory) : nullptr;

    // The original writes the types even if there was no memory.
    neo_HealthBar* healthBar = CreateHealthBar();
    self->healthBar1 = healthBar;
    healthBar->type = kItemHealthBar1;
    healthBar = CreateHealthBar();
    self->healthBar2 = healthBar;
    healthBar->type = kItemHealthBar2;

    memory = Mem_Alloc_00580ED0(sizeof(neo_InventorySelector));
    self->inventorySelector =
        memory != nullptr ? InventorySelector_Ctor_0055AFF0((neo_InventorySelector*)memory) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(WeaponSwapper));
    self->weaponSwapper = memory != nullptr ? WeaponSwapper_Ctor_005557D0((WeaponSwapper*)memory) : nullptr;

    memory = Mem_Alloc_00580ED0(sizeof(neo_ExecutionFrame));
    self->executionFrame =
        memory != nullptr
            ? ExecutionFrame_Ctor_00557FD0((neo_ExecutionFrame*)memory, 0.0f, 0.0f, 0.0f, 0.0f, 162, 150, 101)
            : nullptr;
}

static void SetItemRect(void* item, const float* rect)
{
    HudItem_SetRect_0055ACA0((neo_HudItem*)item, rect[0], rect[1], rect[2], rect[3]);
}

// Switches the HUD items on and puts them where the HUD file says. The stamina bar stays off.
// @fn 0x00559F30 void(ecx)
extern "C" void HudManager_t_ApplyLayout_00559F30(HudManager_t* self)
{
    void** active = self->activeItems;
    HudManager_t_ClearActiveItems_00559F00(self);
    active[0] = nullptr;

    active[kItemPlayerHealthBar] = self->playerHealthBar;
    SetItemRect(active[kItemPlayerHealthBar], g_PlayerHealthBarRect_0075EFA0);

    active[kItemRadar] = self->radar;
    SetItemRect(active[kItemRadar], g_RadarRect_0075EF90);

    active[kItemInvStatus] = self->invStatus;
    SetItemRect(active[kItemInvStatus], g_InventoryStatusRect_0075EF80);
    AT(InvStatusLayout_t*, active[kItemInvStatus], 0xE4) = g_InvStatusLayout_0075F050;

    active[kItemHealthBar1] = self->healthBar1;
    active[kItemHealthBar2] = self->healthBar2;
    SetItemRect(active[kItemHealthBar1], g_LeftHealthBarRect_0075EFC0);
    HudItem_SetTextLayout_0055AD30((neo_HudItem*)active[kItemHealthBar1], 0, g_LeftHealthBarNameX_0075F040,
                                   g_LeftHealthBarNameY_0075F044);
    SetItemRect(active[kItemHealthBar2], g_RightHealthBarRect_0075EFD0);
    HudItem_SetTextLayout_0055AD30((neo_HudItem*)active[kItemHealthBar2], 1, g_RightHealthBarNameX_0075F048,
                                   g_RightHealthBarNameY_0075F04C);

    active[kItemContextButton] = self->contextButtonDisplay;
    SetItemRect(active[kItemContextButton], g_ContextButtonRect_0075EFF0);

    active[kItemQuickTimeButtons] = self->quickTimeButtonsDisplay;
    SetItemRect(active[kItemQuickTimeButtons], g_QuickTimeButtonsRect_0075F000);

    active[kItemInventorySelector] = self->inventorySelector;
    SetItemRect(active[kItemInventorySelector], g_InventorySelectorRect_0075F010);
    ((neo_HudItem*)active[kItemInventorySelector])->visible = false;

    active[kItemWeaponSwapper] = self->weaponSwapper;
    SetItemRect(active[kItemWeaponSwapper], g_WeaponSwapperRect_0075F020);
    WeaponSwapper_SetLayout_005553E0((WeaponSwapper*)active[kItemWeaponSwapper], g_WeaponSwapperLayout_0075F054);

    active[kItemExecutionFrame] = self->executionFrame;
    const float* frameRect = g_ExecutionFrameRect_0075F030;
    SetItemRect(active[kItemExecutionFrame], frameRect);
    ExecutionFrame_LayoutBoxes_00558100((neo_ExecutionFrame*)active[kItemExecutionFrame], frameRect[0], frameRect[1],
                                        frameRect[2], frameRect[3]);
    ((neo_HudItem*)active[kItemExecutionFrame])->visible = true;
}

// ---- Inventory ----------------------------------------------------------------------------------

// Draws the inventory: a frame with a grid of three by three cells, and the weapon icons in it.
// @fn 0x0055B310 void(ecx)
extern "C" void InventorySelector_Render_0055B310(neo_InventorySelector* self)
{
    float cellWidth = (float)((double)self->width / 3.0);
    float cellHeight = (float)((double)self->height / 3.0);
    float marginWidth = (float)((double)cellWidth * 0.5);
    float maxIconHeight = (float)((double)cellHeight * 0.75);

    // Everything is stretched about the middle of the selector to fit the shape of the screen.
    float aspect = g_SaveProfile_007604B0->widescreen != 0 ? 1.7777778f : 1.3333334f;
    float stretch = g_AspectScale_0075A944 * aspect;
    double halfWidth = (double)self->width * 0.5;
    float left = (float)(self->x + halfWidth - halfWidth * stretch);

    InventorySelector_UpdateSlots_0055B0F0(self);
    if (self->state == kSelectorHidden) {
        return;
    }
    InventorySlot_t* slots = &AT(InventorySlot_t, self, 0x54);
    // The original looks for the first slot with an icon here, but gives up if slot 0 has none.
    if (slots[0].icon == nullptr) {
        return;
    }

    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlendSrcAlpha, kBlendInvSrcAlpha);
    CIm_t_DrawSprite_0042041B(left, self->y, stretch * self->width, self->height, 255, 255, 255, 255,
                              self->frameTexture, false, 0, 0);

    for (int32_t i = 0; i < kNumInventorySlots; i++) {
        InventorySlot_t* slot = &slots[i];
        if (slot->icon == nullptr) {
            continue;
        }
        word_t slotColour;  // the function writes a whole word
        WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t_GetInstance_00434CC0(), (uint8_t*)&slotColour,
                                               (word_t)i);
        uint32_t glowColour;
        uint32_t colour = *(const uint32_t*)InventorySlot_t_AddGlow_0055AF60(slot, (uint8_t*)&glowColour,
                                                                               (uint32_t)slotColour);

        const Texture_t* icon = (const Texture_t*)slot->icon;
        uint32_t iconSize = (uint32_t)icon->width < (uint32_t)icon->height ? (uint32_t)icon->width
                                                                          : (uint32_t)icon->height;
        float iconScale = (float)(maxIconHeight / ((double)iconSize * g_IconScale_0075F0C8));

        double cellX = (double)slot->gridX * cellWidth;
        double cellY = (double)slot->gridY * cellHeight;
        // The bottom right corner of the icon.
        float iconRight = (float)(((double)marginWidth + cellWidth) * 0.5 + cellX);
        float iconBottom = (float)(((double)maxIconHeight + cellHeight) * 0.5 + cellY);
        float iconWidth = slot->iconWidth * iconScale;
        float iconHeight = iconScale * slot->iconHeight;

        if (slot->glowing) {
            CIm_t_DrawSprite_0042041B((float)(cellX * stretch + left), (float)(self->y + cellY), cellWidth * stretch,
                                      cellHeight, 255, 255, 255, 255, self->bracketTexture, true, 0, 0);
        }
        CIm_t_DrawSprite_0042041B((float)(((double)iconRight - iconWidth) * stretch + left),
                                  (float)((double)self->y + iconBottom - iconHeight), iconWidth * stretch, iconHeight,
                                  (int32_t)(colour & 0xFF), (int32_t)((colour >> 8) & 0xFF),
                                  (int32_t)((colour >> 16) & 0xFF), (int32_t)(colour >> 24), slot->icon, true, 0, 0);
    }
    PopBlendState_006094F0();
}

// Writes the rounds in the clip and, to the left of them, the rounds in reserve in a lighter colour.
// (0055BA20, which the original jumps to from the function below.)
static void DrawAmmo(neo_InvStatus* self)
{
    if (WeaponSwap_IsShown_0054C0E0() || !InvStatus_IsSelectedWeaponGun_0055B7C0()) {
        return;
    }
    int32_t slot = (int32_t)InvStatus_GetSelectedInventorySlot_0054C1A0();
    const CWeaponCollectable* gun = (const CWeaponCollectable*)PlayerInventoryItem(slot);
    const CAmmoWeapon* weapon = (const CAmmoWeapon*)gun->primaryShot;
    // z and w are the text's scale.
    const Vec4 rect = *(const Vec4*)InvStatusLayout_t_GetAmmoTextRect_00550730(AT(InvStatusLayout_t*, self, 0xE4));
    int32_t red, green, blue, alpha;
    InvStatus_GetSelectedSlotColour_0055B800(&red, &green, &blue, &alpha);

    g_TextEffectOffsetX_0075B694 = 0.001f;
    g_TextEffect_0075B690 = kTextEffectOutline;
    g_TextEffectOffsetY_0075B698 = 0.001f;

    char number[64];
    _snprintf(number, sizeof(number), "%d", weapon->clipAmmo);
    float clipX = (float)((double)rect.x - GetTextWidth8_005440E0(number, rect.z, kTextFont, false));
    SetTextColour_0053F490((word_t)red, (word_t)green, (word_t)blue, (word_t)alpha);
    Print8__0042942B(number, clipX, rect.y, rect.z, rect.w, 0.0f, kTextFont);

    float spacing = *(const float*)InvStatusLayout_t_GetAmmoSpacing_00550740(AT(InvStatusLayout_t*, self, 0xE4));
    _snprintf(number, sizeof(number), "%d", weapon->reserveAmmo);
    float reserveRight = clipX - spacing;
    float reserveX = (float)((double)reserveRight - GetTextWidth8_005440E0(number, rect.z, kTextFont, false));
    red += (int32_t)((255 - red) * 0.20000000298023224);
    green += (int32_t)((255 - green) * 0.20000000298023224);
    blue += (int32_t)((255 - blue) * 0.20000000298023224);
    SetTextColour_0053F490((word_t)red, (word_t)green, (word_t)blue, (word_t)alpha);
    Print8__0042942B(number, reserveX, rect.y, rect.z, rect.w, 0.0f, kTextFont);
    g_TextEffect_0075B690 = kTextEffectNone;
}

// Draws the selected weapon and its ammo, unless the player has only his fists.
// @fn 0x0055BC80 void(ecx)
extern "C" void InvStatus_Render_0055BC80(neo_InvStatus* self)
{
    if (!HudItem_ShouldDraw_0055AD50(self)) {
        return;
    }
    CCollectable* held = (CCollectable*)PlayerInventoryItem(g_SelectedSlot_0075CF38);
    if (held == nullptr || CCollectable_GetType_00526960(held) == kWeaponTypeFists) {
        return;
    }
    InvStatus_DrawWeaponIcon_0055B890(self);
    DrawAmmo(self);
}
