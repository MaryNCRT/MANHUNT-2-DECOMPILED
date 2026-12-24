// HUD: the file with the HUD positions, the countdown and body count, the scrolling text window, the update of the
// weapon slots, the noise rings and script icons on the radar, and two states of the weapon swapper.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/KeyFrameAnimPlayer_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WeaponSwapper.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"

typedef uint16_t wchar16;

enum {
    kFrontendInGame = 2,
    kNumWeaponSlots = 4,  // inventory slots 1 to 4; slot 0 is not shown
    kWeaponTypeFists = 0x10,
    kTextFont = 1,

    // Scrolling of the text window.
    kScrollNone = 0,
    kScrollBack = 1,
    kScrollForward = 2,

    // Special characters of the font.
    kCharMoreAbove = 3,
    kCharMoreBelow = 4,

    // The game's own numbering of the render states.
    kState_TextureAddress = 2,
    kState_AlphaTest = 14,
    kState_Stencil = 0x22,
    kState_StencilPass = 0x25,
    kState_StencilFunction = 0x26,
    kState_StencilReference = 0x27,
    kState_StencilWriteMask = 0x28,

    kStencilZero = 2,
    kStencilReplace = 3,
    kCompareEqual = 3,
    kCompareAlways = 8,

    kBlendOne = 2,
    kBlendSrcAlpha = 5,
    kBlendInvSrcAlpha = 6,

    kSwapperWait = 3,  // WeaponSwapper::state
};

// A map and where it is on the screen; the radar is the MapView_t at 0075CFF8.
struct MapViewData {
    int32_t unk_0;
    float centreX;
    float centreY;
    float width;
    float height;
    float mapWidth;  // the part of the map shown
    float mapHeight;
    float rotation;  // degrees
};
MH2_SIZE(MapViewData, 0x20);

// One entity to draw on the map.
struct MapBlip {
    CEntity* entity;
    uint8_t visible;  // (?) set to 1 for execution areas
    uint8_t unk_5[3];
};
MH2_SIZE(MapBlip, 8);

struct MapBlipRange {
    MapBlip* first;
    MapBlip* last;
};

extern "C" {
int32_t GetFrontendMode_004103A7();
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void Print8__0042942B(const char* text, float x, float y, float scaleX, float scaleY, float a6, int32_t font);
void ParseRect_004349B8(float* rect);
int32_t CPed_SwitchToInventorySlot_00506BE0(CPed* self, int32_t slot, int32_t immediately);
int32_t CCollectable_GetType_00526960(CCollectable* self);
int32_t Sub_0053DEE0();
float GetFontHeight_0053EC60(word_t font, float scale);
int32_t WideStrLen_0053EC90(const wchar16* text);
void TextScript_SkipToken_0053F310();
void SetTextColourIndices_0053F3B0(int32_t corner0, int32_t corner1, int32_t corner2, int32_t corner3);
void SetTextColour_0053F490(word_t red, word_t green, word_t blue, word_t alpha);
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
float GetTextShadowOffsetX_0053FA00();
float GetTextShadowOffsetY_0053FA40();
float GetTextWidth_00543F30(const wchar16* text, float scale, int32_t font, bool scaleForLanguage);
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
void PrintText_00544180(wchar16* text, float x, float y, float scaleX, float scaleY, float a6, int32_t style,
                        bool scaleForLanguage);
void Inventory_ClearIcons_0054C070(void* self);
void WeaponSwap_GetWeapons_0054C110(uint8_t* first, uint8_t* second);
Texture_t* GetWeaponIcon_0054C150(int32_t collectableType, int32_t showName);
void Inventory_MarkChanged_0054C210();
void Map_Shutdown_0054C9D0();
void Map_Reset_0054CA50();
Vec2* Map_WorldToMap_0054CAB0(Vec2* out, float x, float z);
float Map_ScaleLength_0054CC10(float length, float scale);
bool Map_CompareBlips_0054CEB0(const MapBlip* self, const MapBlip* other);
int32_t Map_GetHeightRelation_0054CF90(const Vec3* position);
float DirectionToDegrees_0054D5A0(float x, float y, float z);
void Map_DrawArrowBlip_0054D660(int32_t mapFixed, int32_t heightRelation, const Vec2* position, const Vec3* direction,
                                bool dead, float scale, float mapRotation, uint32_t rgba);
void Map_BlipMedian_0054F3E0(MapBlip* first, MapBlip* middle, MapBlip* last);
KeyFrame_t* KeyFrameAnimPlayer_t_Evaluate_00552240(KeyFrameAnimPlayer_t* self);
void WeaponSwapper_GetBankOffset_00555410(WeaponSwapper* self, float* offset);
void WeaponSwapper_AddLayoutPosition_00555430(WeaponSwapper* self, float* rect);
word_t WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(WeaponSwapperLayout_t* self, word_t rectIndex);
word_t WeaponSwapperLayout_t_GetNextWeaponRect_00556220(WeaponSwapperLayout_t* self, word_t rectIndex);
word_t WeaponSwapperLayout_t_GetNubRect_00556230(WeaponSwapperLayout_t* self, word_t rectIndex);
void* WeaponSwapperLayout_t_GetWaitScale_00556250(WeaponSwapperLayout_t* self);
word_t WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(WeaponSwapperLayout_t* self, word_t rectIndex);
void* WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(WeaponSwapperLayout_t* self, int32_t rectIndex);
Texture_t* TextureManager_t_GetWeaponIcon_00569130(TextureManager_t* self, int32_t collectableType);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void CPlayer_SwitchToBestWeapon_00599D50(CPlayer* self, int32_t a1);
void CIm_t_Flush2D_00608730(word_t useSpecialShader, word_t shaderArgument);
word_t SetBlendFunc_00609480(word_t source, word_t dest);
void SetAlphaBlendDefault_006094B0();
void PushBlendState_006094C0();
word_t PopBlendState_006094F0();
word_t PopRenderState_006095B0();
void PushSetRenderState_00609600(word_t state, word_t value);
void CIm_t_BeginQuads2D_00609AE0(void* texture);
int32_t CIm_t_AddSprite_0060ACD0(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                                 int32_t alpha);
void CIm_t_DrawCircle2D_0060B1D0(float x, float y, float radiusX, float radiusY, float numSegments, int32_t red,
                                 int32_t green, int32_t blue, int32_t alpha, void* texture, bool adjustForAspect);
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);

extern float g_FrameTime_006ECE68;  // seconds
extern char g_ScriptToken_0075A448[];
extern const char* g_ScriptCursor_0075B0E0;

// The text window. Frontend_UpdateTimers (00541850) does the scrolling.
extern const wchar16* g_TextWindowText_00759C50;
extern int32_t g_TextWindowLinesAbove_00759C54;  // lines scrolled out at the top
extern int32_t g_TextWindowStart_0075A428;       // index of the first character shown
extern int32_t g_TextWindowNextLine_0075A42C;    // index of the first character of the second line
extern int32_t g_TextWindowScroll_0075A430;
extern int32_t g_TextWindowAtEnd_0075A438;       // the last word is visible; also set when scrolling forward starts
extern float g_TextWindowOffsetY_0075A43C;       // of a line that is scrolling
extern float g_TextWindowLineHeight_0075A440;

extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_TimersVisible_0075B10C;       // the countdown and the body count are drawn only when it is set
extern int32_t g_MenuRepeatUp_0075B604;
extern int32_t g_MenuRepeatDown_0075B60C;
extern int32_t g_CountdownShown_0075B724;
extern int32_t g_CountdownMinutes_0075B72C;
extern int32_t g_CountdownSeconds_0075B730;
extern int32_t g_BodyCountShown_0075B734;
extern int32_t g_BodyCount_0075B738;

extern TextureManager_t g_TextureManager_0075BDB8;
extern void* g_MapNoiseRingTexture_0075BF60;

extern int32_t g_InventoryEmpty_0075CDEC;
extern int32_t g_SlotRequested_0075CF00;
extern int32_t g_RequestedSlot_0075CF04;
extern int32_t g_WeaponPriority_0075CF20[kNumWeaponSlots];  // inventory slot numbers
extern int32_t g_SelectedPriority_0075CF34;                 // 1 to 4
extern int32_t g_SelectedSlot_0075CF38;
extern int32_t g_InventoryFirstUpdate_0075CF40;
extern int32_t g_InventoryChanged_0075CF44;
extern int32_t g_SlotTypes_0075CF50[kNumWeaponSlots];
extern Texture_t* g_SlotIcons_0075CF60[kNumWeaponSlots];
extern int32_t g_PreviousSlot_0075CF74;
extern int32_t g_SlotJustSelected_0075CF7C;
extern int32_t g_IconsNeedUpdate_0075CF80;
extern CCollectable* g_SlotItems_0075CF84[kNumWeaponSlots];
extern CCollectable* g_PreviousSlotItems_0075CF94[kNumWeaponSlots];
extern float g_SlotSwitchTimer_0075CFA4;
extern float g_PickupHoldTime_0076EB44;
extern float g_Unknown_0076EB48;  // added to the time above

// The area of the noise rings: the top left corner and the size.
extern float g_NoiseAreaX_0075D06C;
extern float g_NoiseAreaY_0075D070;
extern float g_NoiseAreaWidth_0075D074;
extern float g_NoiseAreaHeight_0075D078;

// Positions from the HUD layout file: x, y, width, height.
extern float g_StaticIconRect_0075EF70[4];
extern float g_InventoryStatusRect_0075EF80[4];
extern float g_RadarRect_0075EF90[4];
extern float g_PlayerHealthBarRect_0075EFA0[4];
extern float g_PlayerStaminaBarRect_0075EFB0[4];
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

extern CText g_GlobalText_0075FC9C;
extern CPlayer* g_Player_00789490;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
}
// @abi 0x004103A7 eax()
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0042942B void(s0,s1,s2,s3,s4,s5,s6)
// @abi 0x004349B8 void(s0)
// @abi 0x00506BE0 eax(ecx,s0,s1)
// @abi 0x00526960 eax(ecx)
// @abi 0x0053DEE0 eax()
// @abi 0x0053EC60 st0(s0,s1)
// @abi 0x0053EC90 eax(s0)
// @abi 0x0053F310 void()
// @abi 0x0053F3B0 void(s0,s1,s2,s3)
// @abi 0x0053F490 void(s0,s1,s2,s3)
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
// @abi 0x0053FA00 st0()
// @abi 0x0053FA40 st0()
// @abi 0x00543F30 st0(s0,s1,s2,s3:b)
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
// @abi 0x00544180 void(s0,s1,s2,s3,s4,s5,s6,s7:b)
// @abi 0x0054C070 void(ecx)
// @abi 0x0054C110 void(s0,s1)
// @abi 0x0054C150 eax(s0,s1)
// @abi 0x0054C210 void()
// @abi 0x0054C9D0 void()
// @abi 0x0054CA50 void()
// @abi 0x0054CAB0 eax(s0,s1,s2)
// @abi 0x0054CC10 st0(s0,s1)
// @abi 0x0054CEB0 al(ecx,s0)
// @abi 0x0054CF90 eax(s0)
// @abi 0x0054D5A0 st0(s0,s1,s2)
// @abi 0x0054D660 void(s0,s1,s2,s3,s4:b,s5,s6,s7)
// @abi 0x0054F3E0 void(s0,s1,s2)
// @abi 0x00552240 eax(ecx)
// @abi 0x00555410 void(ecx,s0)
// @abi 0x00555430 void(ecx,s0)
// @abi 0x00556210 eax(ecx,s0)
// @abi 0x00556220 eax(ecx,s0)
// @abi 0x00556230 eax(ecx,s0)
// @abi 0x00556250 eax(ecx)
// @abi 0x00556270 eax(ecx,s0)
// @abi 0x00556290 eax(ecx,s0)
// @abi 0x00569130 eax(ecx,s0)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x00599D50 void(ecx,s0)
// @abi 0x00608730 void(s0,s1)
// @abi 0x00609480 eax(s0,s1)
// @abi 0x006094B0 void()
// @abi 0x006094C0 void()
// @abi 0x006094F0 eax()
// @abi 0x006095B0 eax()
// @abi 0x00609600 void(s0,s1)
// @abi 0x00609AE0 void(s0)
// @abi 0x0060ACD0 eax(s0,s1,s2,s3,s4,s5,s6,s7)
// @abi 0x0060B1D0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10:b)
// @abi 0x0060BFC0 eax(s0,s1)

// ---- Layout file --------------------------------------------------------------------------------

static void ReadScriptToken()
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", g_ScriptToken_0075A448);
    TextScript_SkipToken_0053F310();
}

static void ReadScriptFloat(float* value)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", value);
    TextScript_SkipToken_0053F310();
}

static bool TokenIs(const char* name)
{
    return strcmp(g_ScriptToken_0075A448, name) == 0;
}

// Reads the positions of all HUD items, up to <END>.
// @fn 0x00559870 void()
extern "C" void HudLayout_OnToken_00559870()
{
    ReadScriptToken();
    while (!TokenIs("<END>")) {
        if (TokenIs("HID_STATIC_ICON")) {
            ParseRect_004349B8(g_StaticIconRect_0075EF70);
        } else if (TokenIs("HID_INVENTORY_STATUS")) {
            ParseRect_004349B8(g_InventoryStatusRect_0075EF80);
        }

        if (TokenIs("HID_RADAR")) {
            ParseRect_004349B8(g_RadarRect_0075EF90);
        } else if (TokenIs("HID_HEALTHBAR_PLAYER")) {
            ParseRect_004349B8(g_PlayerHealthBarRect_0075EFA0);
        } else if (TokenIs("HID_STAMINABAR_PLAYER")) {
            ParseRect_004349B8(g_PlayerStaminaBarRect_0075EFB0);
        } else if (TokenIs("HID_HEALTHBAR_LEFT_TOP")) {
            ParseRect_004349B8(g_LeftHealthBarRect_0075EFC0);
        } else if (TokenIs("HID_HEALTHBAR_LEFT_TOP_NAME_POS")) {
            ReadScriptFloat(&g_LeftHealthBarNameX_0075F040);
            ReadScriptFloat(&g_LeftHealthBarNameY_0075F044);
        } else if (TokenIs("HID_HEATHBAR_RIGHT_TOP")) {  // spelled like this
            ParseRect_004349B8(g_RightHealthBarRect_0075EFD0);
        } else if (TokenIs("HID_HEALTHBAR_RIGHT_TOP_NAME_POS")) {
            ReadScriptFloat(&g_RightHealthBarNameX_0075F048);
            ReadScriptFloat(&g_RightHealthBarNameY_0075F04C);
        } else if (TokenIs("HID_CONTEXT_BUTTON_DISPLAY")) {
            ParseRect_004349B8(g_ContextButtonRect_0075EFF0);
        } else if (TokenIs("HID_QUICK_TIME_BUTTONS")) {
            ParseRect_004349B8(g_QuickTimeButtonsRect_0075F000);
        } else if (TokenIs("HID_INVENTORY_SELECTOR")) {
            ParseRect_004349B8(g_InventorySelectorRect_0075F010);
        } else if (TokenIs("HID_WEAPON_SWAPPER")) {
            ParseRect_004349B8(g_WeaponSwapperRect_0075F020);
        }

        if (TokenIs("HID_EXECUTION_FRAME")) {
            ParseRect_004349B8(g_ExecutionFrameRect_0075F030);
        }
        ReadScriptToken();
    }
}

// ---- Countdown and body count -------------------------------------------------------------------

static void SetShadowColour()
{
    SetTextColour_0053F490(0, 0, 0, 0xFF);
}

static void SetGreyColour()
{
    SetTextColour_0053F490(0x96, 0x96, 0x96, 0xFF);
}

// Prints a grey text with its black shadow. shadowY is the position of the shadow, not its distance.
static void PrintWithShadow8(const char* text, float x, float y, float shadowOffsetX, float shadowY)
{
    const float kScale = 1.5f;
    SetShadowColour();
    Print8__0042942B(text, shadowOffsetX + x, shadowY, kScale, kScale, 0.0f, kTextFont);
    SetGreyColour();
    Print8__0042942B(text, x, y, kScale, kScale, 0.0f, kTextFont);
}

// Draws the time left as minutes:seconds in the top right corner.
// @fn 0x00544460 void()
extern "C" void DrawCountdownTimer_00544460()
{
    const float kScale = 1.5f;
    const float kRight = 0.956f;
    const float kTop = 0.06f;

    if (g_TimersVisible_0075B10C == 0 || GetFrontendMode_004103A7() != kFrontendInGame || g_CountdownShown_0075B724 == 0) {
        return;
    }
    float shadowOffsetX = GetTextShadowOffsetX_0053FA00();
    float shadowY = GetTextShadowOffsetY_0053FA40();
    float twoDigitsWidth = GetTextWidth8_005440E0("88", kScale, kTextFont, false);

    char minutes[8];
    char seconds[8];
    sprintf(minutes, "%d", g_CountdownMinutes_0075B72C);
    sprintf(seconds, g_CountdownSeconds_0075B730 < 10 ? "0%d" : "%d", g_CountdownSeconds_0075B730);

    float x = kRight - GetTextWidth8_005440E0(seconds, kScale, kTextFont, false);
    shadowY = shadowY + kTop;
    PrintWithShadow8(seconds, x, kTop, shadowOffsetX, shadowY);

    x = (float)((double)kRight - twoDigitsWidth * (double)1.13f);
    PrintWithShadow8(":", x, kTop, shadowOffsetX, shadowY);

    float minutesRight = (float)(x - twoDigitsWidth * (double)0.13f);
    x = minutesRight - GetTextWidth8_005440E0(minutes, kScale, kTextFont, false);
    PrintWithShadow8(minutes, x, kTop, shadowOffsetX, shadowY);
}

// Draws the body count, a title with the number below it, at the top in the middle.
// @fn 0x00544780 void()
extern "C" void DrawBodyCount_00544780()
{
    const float kTop = 0.06f;
    const float kTitleScaleX = 1.2f;
    const float kTitleScaleY = 0.8f;
    const float kNumberScale = 1.5f;

    if (g_TimersVisible_0075B10C == 0 || GetFrontendMode_004103A7() != kFrontendInGame || g_BodyCountShown_0075B734 == 0) {
        return;
    }
    float titleHeight = GetFontHeight_0053EC60(kTextFont, kTitleScaleY);
    float shadowOffsetX = GetTextShadowOffsetX_0053FA00();
    float shadowOffsetY = GetTextShadowOffsetY_0053FA40();
    char number[12];
    sprintf(number, "%d", g_BodyCount_0075B738);

    wchar16* title = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "BOCOUNT", nullptr);
    float x = (float)(0.5 - GetTextWidth_00543F30(title, kTitleScaleX, kTextFont, false) * 0.5);
    SetShadowColour();
    PrintText_00544180(title, x + shadowOffsetX, shadowOffsetY + kTop, kTitleScaleX, kTitleScaleY, 0.0f, kTextFont, false);
    SetGreyColour();
    PrintText_00544180(title, x, kTop, kTitleScaleX, kTitleScaleY, 0.0f, kTextFont, false);

    float y = titleHeight + kTop;
    x = (float)(0.5 - GetTextWidth8_005440E0(number, kNumberScale, kTextFont, false) * 0.5);
    PrintWithShadow8(number, x, y, shadowOffsetX, shadowOffsetY + y);
}

// ---- Text window --------------------------------------------------------------------------------

// Draws a framed window with word-wrapped text that the player can scroll, one line at a time.
// Signs at the lower right tell that there is more text above or below.
// @fn 0x005449E0 void(s0,s1,s2,s3,s4,s5,s6,s7)
extern "C" void DrawTextWindow_005449E0(float x, float y, float width, float height, float scaleX, float scaleY,
                                        int32_t font, float marginTop)
{
    const float kBorderX = 0.005f;
    const int32_t kFirstLine = 1000;  // the line counter starts here; 0 stops counting

    float left = x + 0.01f;
    float top = (float)((double)y + marginTop - (double)0.02f);
    float penX = left;
    float penY = top;
    int32_t position = g_TextWindowStart_0075A428;
    int32_t line = kFirstLine;
    bool ended = false;
    bool canScrollBack = true;  // stays set until the player scrolls back
    wchar16 character[2] = {0, 0};

    // The background and its four borders.
    CIm_t_BeginQuads2D_00609AE0(nullptr);
    CIm_t_AddSprite_0060ACD0(x, y, width, height + 0.007352941f, 0x20, 0x64, 0x20, 0xB4);
    float borderTop = y - 0.01f;
    CIm_t_AddSprite_0060ACD0(x, borderTop, width, 0.01f, 0x20, 0x3C, 0x20, 0xB4);
    double bottom = (double)y + height;
    CIm_t_AddSprite_0060ACD0(x, (float)bottom, width, 0.05f, 0x20, 0x3C, 0x20, 0xB4);
    float borderHeight = height + 0.06f;
    CIm_t_AddSprite_0060ACD0(x - kBorderX, borderTop, kBorderX, borderHeight, 0x20, 0x3C, 0x20, 0xB4);
    double right = (double)x + width;
    CIm_t_AddSprite_0060ACD0((float)right, borderTop, kBorderX, borderHeight, 0x20, 0x3C, 0x20, 0xB4);
    CIm_t_Flush2D_00608730(0, 0);

    SetTextColourIndices_0053F3B0(10, 10, 2, 2);
    float lineHeight = GetFontHeight_0053EC60((word_t)font, scaleY);
    character[0] = ' ';
    float spaceWidth = GetTextWidth_00543F30(character, scaleX, font, true);
    g_TextWindowLineHeight_0075A440 = lineHeight;
    double usableWidth = (double)width - (double)0.01f;
    double textBottom = (double)top + height;

    do {
        // Take the next word, and skip the space after it. The original does not check the length.
        wchar16 word[248];
        int32_t length = 0;
        wchar16 next = g_TextWindowText_00759C50[position];
        do {
            if (next == 0) {
                ended = true;
                break;
            }
            position++;
            word[length++] = next;
            next = g_TextWindowText_00759C50[position];
        } while (next != ' ');
        if (!ended) {
            position++;
        }
        word[length] = 0;

        float wordWidth = GetTextWidth_00543F30(word, scaleX, font, true);
        if (usableWidth < (double)wordWidth + penX - x) {
            if (usableWidth < (double)wordWidth + left - x) {
                SetTextColourIndices_0053F3B0(6, 6, 2, 2);
                Print8__0042942B("### Window X size too small! ###", (float)(right + (double)0.01f),
                                 (float)(bottom + (double)0.028f), 0.55f, 1.3f, 0.0f, kTextFont);
            }
            penX = left;
            penY = lineHeight + penY;
            if (line != 0) {
                line++;
            }
        }

        // The first word of the second line is where the text starts after scrolling forward.
        int32_t inputBlocked = g_Unknown_0075B0F4;
        if (line == kFirstLine + 1 && inputBlocked == 0 && g_MenuRepeatDown_0075B60C != 0 && !ended
            && g_TextWindowAtEnd_0075A438 == 0 && g_TextWindowScroll_0075A430 == kScrollNone) {
            g_TextWindowNextLine_0075A42C = position - WideStrLen_0053EC90(word) - 1;
            g_TextWindowScroll_0075A430 = kScrollForward;
            line = 0;
            g_TextWindowAtEnd_0075A438 = 1;
        }
        if (canScrollBack && inputBlocked == 0 && g_MenuRepeatUp_0075B604 != 0
            && g_TextWindowScroll_0075A430 == kScrollNone) {
            g_TextWindowScroll_0075A430 = kScrollBack;
            canScrollBack = false;
        }

        double lineY = (double)g_TextWindowOffsetY_0075A43C + penY;
        if (lineHeight + lineY > textBottom) {
            character[0] = kCharMoreBelow;
            PrintText_00544180(character, (float)(right - (double)0.03f), (float)(bottom + 0.0), 1.0f, 1.2f, 0.0f,
                               kTextFont, false);
            g_TextWindowAtEnd_0075A438 = 0;
            break;
        }
        if (ended) {
            g_TextWindowAtEnd_0075A438 = 1;
        }
        if (top < lineHeight * 0.5 + lineY) {
            PrintText_00544180(word, penX, (float)lineY, scaleX, scaleY, 0.0f, font, false);
        }
        penX = (float)((double)GetTextWidth_00543F30(word, scaleX, font, true) + spaceWidth + penX);
    } while (!ended);

    if (g_TextWindowLinesAbove_00759C54 > 0) {
        character[0] = kCharMoreAbove;
        PrintText_00544180(character, (float)(right - (double)0.06f), (float)(bottom + 0.0), 1.0f, 1.2f, 0.0f, kTextFont,
                           false);
    }
}

// ---- Weapon slots -------------------------------------------------------------------------------

// Follows the player's four weapon slots: selects new weapons, keeps the icons up to date, and
// switches the player to the selected slot after a short time.
// @fn 0x0054C430 void()
extern "C" void Inventory_Update_0054C430()
{
    if (g_InventoryFirstUpdate_0075CF40 != 0) {
        Inventory_MarkChanged_0054C210();
        g_InventoryFirstUpdate_0075CF40 = 0;
    }

    CPlayer* player = g_Player_00789490;
    int32_t currentSlot = player->currentSlot;
    CInventory* inventory = (CInventory*)player->inventory;
    for (int32_t i = 0; i < kNumWeaponSlots; i++) {
        g_SlotItems_0075CF84[i] = (CCollectable*)inventory->slots[i + 1];
    }
    // Slot 3 does not count.
    g_InventoryEmpty_0075CDEC = g_SlotItems_0075CF84[0] == nullptr && g_SlotItems_0075CF84[1] == nullptr
                                && g_SlotItems_0075CF84[3] == nullptr;

    if (g_SlotRequested_0075CF00 == 0) {
        for (int32_t i = 0; i < kNumWeaponSlots; i++) {
            if (g_PreviousSlotItems_0075CF94[i] != nullptr && g_SlotItems_0075CF84[i] == nullptr) {
                CPlayer_SwitchToBestWeapon_00599D50(player, 0);
            }
        }
    }
    if (g_SlotRequested_0075CF00 == 0) {  // the calls above may have requested a slot
        bool selectNew = (g_PreviousSlot_0075CF74 == 0 && currentSlot != 0)
                         || (g_SelectedSlot_0075CF38 == 3 && g_SlotItems_0075CF84[2] == nullptr);
        for (int32_t i = 0; i < kNumWeaponSlots; i++) {
            if (g_SlotItems_0075CF84[i] != g_PreviousSlotItems_0075CF94[i]) {
                if (selectNew) {
                    g_SelectedSlot_0075CF38 = i + 1;
                }
                g_IconsNeedUpdate_0075CF80 = 1;
            }
        }
    } else {
        g_SelectedSlot_0075CF38 = g_RequestedSlot_0075CF04;
        g_IconsNeedUpdate_0075CF80 = 1;
    }
    for (int32_t i = 0; i < kNumWeaponSlots; i++) {
        g_PreviousSlotItems_0075CF94[i] = g_SlotItems_0075CF84[i];
    }
    g_PreviousSlot_0075CF74 = currentSlot;

    // An empty slot 3 shows the fists.
    bool showFists = g_SlotItems_0075CF84[2] == nullptr;
    if (g_SlotRequested_0075CF00 != 0 && g_RequestedSlot_0075CF04 == 0) {
        g_SelectedSlot_0075CF38 = 3;
        showFists = true;
    }
    if (showFists) {
        g_SlotTypes_0075CF50[2] = kWeaponTypeFists;
        g_SlotIcons_0075CF60[2] = TextureManager_t_GetWeaponIcon_00569130(&g_TextureManager_0075BDB8, kWeaponTypeFists);
    }

    if (g_IconsNeedUpdate_0075CF80 != 0) {
        Inventory_MarkChanged_0054C210();
        Inventory_ClearIcons_0054C070(nullptr);  // does not use its argument
        for (int32_t i = 0; i < kNumWeaponSlots; i++) {
            CCollectable* item = g_SlotItems_0075CF84[i];
            if (item != nullptr) {
                Texture_t* icon = GetWeaponIcon_0054C150(CCollectable_GetType_00526960(item), 0);
                g_SlotTypes_0075CF50[i] = CCollectable_GetType_00526960(item);
                g_SlotIcons_0075CF60[i] = icon;
            }
        }
        g_IconsNeedUpdate_0075CF80 = 0;
    }

    int32_t selectedSlot = g_SelectedSlot_0075CF38;
    void* selectedItem = inventory->slots[selectedSlot];
    if (Sub_0053DEE0() == 0) {
        if (selectedItem == nullptr) {
            CPed_SwitchToInventorySlot_00506BE0(player, 0, 0);
        } else if (currentSlot != selectedSlot) {
            float switchTime = g_Unknown_0076EB48 + g_PickupHoldTime_0076EB44;
            float seconds = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
            g_SlotSwitchTimer_0075CFA4 = seconds + g_SlotSwitchTimer_0075CFA4;
            if (switchTime < g_SlotSwitchTimer_0075CFA4) {
                g_SlotSwitchTimer_0075CFA4 = 0.0f;
                CPed_SwitchToInventorySlot_00506BE0(player, selectedSlot, 0);
            }
        }
    }

    if (g_InventoryChanged_0075CF44 != 0) {
        g_InventoryChanged_0075CF44 = 0;
        for (int32_t i = 0; i < kNumWeaponSlots; i++) {
            if (g_WeaponPriority_0075CF20[i] == selectedSlot) {
                g_SelectedPriority_0075CF34 = i + 1;
                break;
            }
        }
    }
    g_SlotJustSelected_0075CF7C = 0;
    g_SlotRequested_0075CF00 = 0;
}

// ---- Map ----------------------------------------------------------------------------------------

// Draws a noise ring on the radar. The stencil buffer keeps it inside the round radar: first the
// surroundings are set to 0, then the circle of the radar to FF, and the ring is drawn only there.
// @fn 0x0054CC70 void(s0,s1,s2,s3)
extern "C" void Map_DrawNoiseRing_0054CC70(const Vec2* position, float radius, int32_t alpha, float scale)
{
    SetRenderState_0060BFC0(kState_AlphaTest, 0);
    SetBlendFunc_00609480(kBlendOne, kBlendOne);
    PushSetRenderState_00609600(kState_TextureAddress, 0);
    SetRenderState_0060BFC0(kState_Stencil, 1);
    SetRenderState_0060BFC0(kState_StencilWriteMask, 0xFF);
    SetRenderState_0060BFC0(kState_StencilFunction, kCompareAlways);
    SetRenderState_0060BFC0(kState_StencilReference, 0);
    SetRenderState_0060BFC0(kState_StencilPass, kStencilZero);
    double halfWidth = g_NoiseAreaWidth_0075D074 * 0.5;
    double halfHeight = g_NoiseAreaHeight_0075D078 * 0.5;
    CIm_t_DrawSprite_0042041B((float)(g_NoiseAreaX_0075D06C - halfWidth), (float)(g_NoiseAreaY_0075D070 - halfHeight),
                              (float)(halfWidth * 4.0), (float)(halfHeight * 4.0), 0, 0, 0, 0xFF, nullptr, false, 0, 0);

    SetRenderState_0060BFC0(kState_StencilReference, 0xFF);
    SetRenderState_0060BFC0(kState_StencilPass, kStencilReplace);
    halfWidth = g_NoiseAreaWidth_0075D074 * 0.5;
    halfHeight = g_NoiseAreaHeight_0075D078 * 0.5;
    CIm_t_DrawCircle2D_0060B1D0((float)(halfWidth + g_NoiseAreaX_0075D06C), (float)(g_NoiseAreaY_0075D070 + halfHeight),
                                (float)halfWidth, (float)halfHeight, 24.0f, 0, 0, 0, 0xFF, nullptr, false);

    SetRenderState_0060BFC0(kState_StencilFunction, kCompareEqual);
    float size = Map_ScaleLength_0054CC10(radius + radius, scale);
    double halfSize = size * 0.5;
    float halfSizeX = (float)(halfSize * g_ScreenHeight_0079BF40 / g_ScreenWidth_0079BF3C);
    SetRenderState_0060BFC0(kState_AlphaTest, 1);
    SetAlphaBlendDefault_006094B0();
    CIm_t_DrawSprite_0042041B(position->x - halfSizeX, position->y - (float)halfSize, size, size, 0x80, 0x36, 0x36,
                              alpha * 2, g_MapNoiseRingTexture_0075BF60, true, 0, 0);

    SetRenderState_0060BFC0(kState_Stencil, 0);
    SetRenderState_0060BFC0(kState_AlphaTest, 0);
    PopRenderState_006095B0();
    SetAlphaBlendDefault_006094B0();
}

// @fn 0x0054D590 void()
extern "C" void Map_Restart_0054D590()
{
    Map_Shutdown_0054C9D0();
    Map_Reset_0054CA50();
}

// Draws a script icon on the map as an arrow. An icon outside the shown part is drawn at the edge,
// and one that is twice as far away or more is not drawn.
// @fn 0x0054DC60 void(ecx,s0)
extern "C" void RadarIcon_t_Draw_0054DC60(RadarIcon_t* self, const MapViewData* view)
{
    Vec2 iconOnMap;
    Map_WorldToMap_0054CAB0(&iconOnMap, self->position[0], self->position[2]);
    const Vec3* playerPosition = (const Vec3*)(AT(uint8_t*, g_Player_00789490->clump, 0) + 0x70);
    Vec2 playerOnMap;
    Map_WorldToMap_0054CAB0(&playerOnMap, playerPosition->x, playerPosition->z);

    Vec2 offset = {iconOnMap.x - playerOnMap.x, iconOnMap.y - playerOnMap.y};
    Vec2 direction = offset;
    float distance = (float)sqrt((float)((double)offset.x * offset.x + (double)offset.y * offset.y));
    float viewRadius = view->mapWidth * 0.5f;
    if (view->mapWidth < distance) {
        return;
    }
    float shownDistance = viewRadius <= distance ? viewRadius : distance;
    if (offset.x != 0.0f || offset.y != 0.0f) {
        direction.x = offset.x / distance;
        direction.y = offset.y / distance;
    }

    const double kDegreesToRadians = 0.017453f;
    float angle = (float)(((double)DirectionToDegrees_0054D5A0(direction.x, 0.0f, -direction.y) + view->rotation + 90.0)
                          * kDegreesToRadians);
    float alongX = (float)cos(angle) * shownDistance;
    float alongY = (float)sin(angle) * shownDistance;
    Vec2 onScreen;
    onScreen.x = (float)((double)view->width * alongX / view->mapWidth);
    onScreen.y = (float)((double)view->height * alongY / view->mapHeight);
    onScreen.x = view->centreX + onScreen.x;
    onScreen.y = view->centreY + onScreen.y;

    float scale = view->height / view->mapHeight;
    int32_t heightRelation = Map_GetHeightRelation_0054CF90((const Vec3*)self->position);
    Map_DrawArrowBlip_0054D660(0, heightRelation, &onScreen, (const Vec3*)self->direction, false, scale, view->rotation,
                               self->colour);
}

static void SwapBlips(MapBlip* a, MapBlip* b)
{
    MapBlip old = *a;
    *a = *b;
    *b = old;
}

// Part of std::sort: splits the range around a middle value. Returns in `middle` the blips that are
// equal to it; the ones before belong in front of them and the ones after behind them.
// @fn 0x0054F680 void(s0,s1,s2)
extern "C" void Map_BlipPartition_0054F680(MapBlipRange* middle, MapBlip* first, MapBlip* last)
{
    MapBlip* equalFirst = first + (last - first) / 2;
    Map_BlipMedian_0054F3E0(first, equalFirst, last - 1);
    MapBlip* equalLast = equalFirst + 1;

    // Take in the equal neighbours on both sides.
    while (first < equalFirst && !Map_CompareBlips_0054CEB0(equalFirst - 1, equalFirst)
           && !Map_CompareBlips_0054CEB0(equalFirst, equalFirst - 1)) {
        equalFirst--;
    }
    while (equalLast < last && !Map_CompareBlips_0054CEB0(equalLast, equalFirst)
           && !Map_CompareBlips_0054CEB0(equalFirst, equalLast)) {
        equalLast++;
    }

    MapBlip* right = equalLast;  // from here to the end is still to be looked at
    MapBlip* left = equalFirst;  // and from the start to here
    for (;;) {
        for (; right < last; right++) {
            if (Map_CompareBlips_0054CEB0(equalFirst, right)) {
                continue;  // belongs on this side
            }
            if (Map_CompareBlips_0054CEB0(right, equalFirst)) {
                break;
            }
            SwapBlips(equalLast, right);
            equalLast++;
        }
        for (; first < left; left--) {
            if (Map_CompareBlips_0054CEB0(left - 1, equalFirst)) {
                continue;
            }
            if (Map_CompareBlips_0054CEB0(equalFirst, left - 1)) {
                break;
            }
            equalFirst--;
            SwapBlips(equalFirst, left - 1);
        }

        if (left == first && right == last) {
            middle->first = equalFirst;
            middle->last = equalLast;
            return;
        }
        if (left == first) {  // no room on the left: move the equal ones to the right
            if (equalLast != right) {
                SwapBlips(equalFirst, equalLast);
            }
            equalLast++;
            SwapBlips(equalFirst, right);
            equalFirst++;
            right++;
        } else if (right == last) {  // no room on the right: move them to the left
            left--;
            equalFirst--;
            if (left != equalFirst) {
                SwapBlips(left, equalFirst);
            }
            equalLast--;
            SwapBlips(equalFirst, equalLast);
        } else {
            left--;
            SwapBlips(right, left);
            right++;
        }
    }
}

// ---- Weapon swapper -----------------------------------------------------------------------------

// Where the swapper is on the screen now.
static Vec2 GetSwapperPosition(WeaponSwapper* self)
{
    float position[2] = {0.0f, 0.0f};
    WeaponSwapper_GetBankOffset_00555410(self, position);
    WeaponSwapper_AddLayoutPosition_00555430(self, position);
    return {position[0], position[1]};
}

static void DrawWeaponIcon(float x, float y, float width, float height, void* texture, uint32_t colour, int32_t rectIndex)
{
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, true, rectIndex == 0);
    CIm_t_DrawSprite_0042041B(x, y, width, height, colour & 0xFF, colour >> 8 & 0xFF, colour >> 16 & 0xFF, colour >> 24,
                              texture, false, 0, 0);
}

// The nub is a small picture beside the icons that fades in and out.
static void DrawNub(WeaponSwapper* self, Vec2 position, int32_t rectIndex)
{
    const Vec4 rect = *(const Vec4*)WeaponSwapperLayout_t_GetNubRect_00556230(self->layout, (word_t)rectIndex);
    float x = rect.x + position.x;
    float y = rect.y + position.y;
    float width = rect.z;
    float height = rect.w;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, true, rectIndex == 0);
    CIm_t_DrawSprite_0042041B(x, y, width, height, 0xFF, 0xFF, 0xFF, (int32_t)self->nubAlpha, self->nubTexture, false, 0,
                              0);
}

// State 3: both weapons stand still, with the nub.
// @fn 0x00555470 void(ecx,s0,s1,s2,s3)
extern "C" void WeaponSwapper_DrawWait_00555470(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                                int32_t rectIndex)
{
    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlendSrcAlpha, kBlendInvSrcAlpha);
    Vec2 position = GetSwapperPosition(self);
    const Vec2 scale = *(const Vec2*)WeaponSwapperLayout_t_GetWaitScale_00556250(self->layout);

    Vec4 rect = *(const Vec4*)WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(self->layout, (word_t)rectIndex);
    DrawWeaponIcon(position.x + rect.x, position.y + rect.y, scale.x * rect.z, scale.y * rect.w, texture, colour,
                   rectIndex);
    rect = *(const Vec4*)WeaponSwapperLayout_t_GetNextWeaponRect_00556220(self->layout, (word_t)rectIndex);
    DrawWeaponIcon(position.x + rect.x, position.y + rect.y, scale.x * rect.z, scale.y * rect.w, nextTexture, colour,
                   rectIndex);
    DrawNub(self, position, rectIndex);
    PopBlendState_006094F0();
}

// Evaluates the current animation: the offset and the scale come from two separate calls.
static KeyFrame_t EvaluateSwivel(WeaponSwapper* self)
{
    KeyFrameAnimPlayer_t* player = (KeyFrameAnimPlayer_t*)&self->anim;  // the player starts at this member
    KeyFrame_t result;
    const KeyFrame_t* key = KeyFrameAnimPlayer_t_Evaluate_00552240(player);
    result.offsetX = key->offsetX;
    result.offsetY = key->offsetY;
    key = KeyFrameAnimPlayer_t_Evaluate_00552240(player);
    result.scaleX = key->scaleX;
    result.scaleY = key->scaleY;
    result.time = 0.0f;
    return result;
}

// State 4: the two weapons change places. Their positions come from the animations alone, only the
// sizes from the layout. At the end the swapper takes over the new weapons and waits again.
// @fn 0x00555B60 void(ecx,s0,s1,s2,s3)
extern "C" void WeaponSwapper_DrawSwivel_00555B60(WeaponSwapper* self, void* texture, void* nextTexture, uint32_t colour,
                                                  int32_t rectIndex)
{
    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlendSrcAlpha, kBlendInvSrcAlpha);
    Vec2 position = GetSwapperPosition(self);

    self->anim =
        (KeyFrameAnim_t*)WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(self->layout, (word_t)rectIndex);
    KeyFrame_t key = EvaluateSwivel(self);
    Vec4 rect = *(const Vec4*)WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(self->layout, (word_t)rectIndex);
    DrawWeaponIcon(key.offsetX + position.x, key.offsetY + position.y, key.scaleX * rect.z, key.scaleY * rect.w, texture,
                   colour, rectIndex);

    self->anim = (KeyFrameAnim_t*)WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(self->layout, rectIndex);
    key = EvaluateSwivel(self);
    rect = *(const Vec4*)WeaponSwapperLayout_t_GetNextWeaponRect_00556220(self->layout, (word_t)rectIndex);
    DrawWeaponIcon(key.offsetX + position.x, key.offsetY + position.y, key.scaleX * rect.z, key.scaleY * rect.w,
                   nextTexture, colour, rectIndex);
    DrawNub(self, position, rectIndex);
    PopBlendState_006094F0();

    if (self->anim != nullptr && self->animTime > self->anim->duration) {
        WeaponSwap_GetWeapons_0054C110((uint8_t*)&self->currentWeapon, (uint8_t*)&self->nextWeapon);
        self->state = kSwapperWait;
        self->animating = false;
        self->resetTime = true;
    }
}
