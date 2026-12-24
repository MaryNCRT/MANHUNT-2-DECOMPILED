// HUD: script map icons, sorting of the map blips, the weapon swapper, the buttons shown during
// an execution, and the manager that owns all HUD items.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"
#include "mh2/classes/WeaponSwapper.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"
#include "mh2/classes/cAI_Manager_t.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_ExecutionFrame.h"
#include "mh2/classes/neo_HudItem.h"

enum {
    kNumExecutionBoxes = 15,
    kNumActiveItems = 13,
    kActiveItemExecutionFrame = 12,

    kAllHudItems = 300,

    kExecutionBoxFinished = 7,   // (?) last state, never left by RaiseState
    kExecutionBoxFadedOut = 6,    // animState
    kExecutionBoxFrameMs = 100,
};

// One entity to draw on the map.
struct MapBlip {
    CEntity* entity;
    uint8_t visible;  // (?) set to 1 for execution areas
    uint8_t unk_5[3];
};
MH2_SIZE(MapBlip, 8);

template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

extern "C" {
int32_t cAI_Manager_t_IsPlayerSpotted_00427FF6(cAI_Manager_t* self);
void VectorPushBack4_004ACA20(StdVector<RadarIcon_t*>* self, RadarIcon_t* const* value);
void TextScript_SkipToken_0053F310();
bool Map_CompareBlips_0054CEB0(const MapBlip* self, const MapBlip* other);
int32_t Map_GetColourById_0054D2D0(int32_t id, uint8_t* rgba);
void RadarIcon_t_MoveTo_0054D3D0(RadarIcon_t* self, const float* position, float seconds);
void RadarIcon_t_StartWander_0054D450(RadarIcon_t* self, const float* centre, float radius, float speed);
void RadarIcon_t_StartPatrol_0054D4B0(RadarIcon_t* self, const float* a, const float* b, float unused, float speed);
void Map_BlipPushHeap_0054D520(MapBlip* blips, int32_t hole, int32_t top, MapBlip value);
RadarIcon_t* RadarIcon_t_Ctor_0054DBA0(RadarIcon_t* self, const char* name);
void RadarIcon_t_Draw_0054DC60(RadarIcon_t* self, void* map);
RadarIcon_t* RadarIcon_Find_0054DE80(const char* name);
void RadarIcon_t_Update_0054F4C0(RadarIcon_t* self, int32_t elapsedMs);
const float* WeaponSwapperLayout_t_GetLeftBankOffset_00556240(WeaponSwapperLayout_t* self);
float WeaponSwapperLayout_t_GetNubAlphaFreq_00556260(WeaponSwapperLayout_t* self);
void ExecutionBox_SetButton_005577A0(neo_ExecutionBox* self, int32_t button);
neo_ExecutionBox* ExecutionBox_Ctor_00557900(neo_ExecutionBox* self, float x, float y, float width, float height,
                                             int32_t red, int32_t green, int32_t blue);
void* HudItem_CtorRectColour_0055AC10(neo_HudItem* self, float x, float y, float width, float height,
                                      int32_t red, int32_t green, int32_t blue);
void HudItem_SetRect_0055ACA0(neo_HudItem* self, float x, float y, float width, float height);
void HudItem_SetText_0055ACE0(neo_HudItem* self, const String_t* text);
const float* ReturnThis_0056ABD0(WeaponSwapperLayout_t* self);
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void CTextOverlay_SetPriority_0058A0E0(CTextOverlay* self, int32_t priority);
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
int32_t CPlayer_IsExecuting_005981B0(CPlayer* self);
void String_t_Dtor_005FDB40(String_t* self);

extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t vt_neo_ExecutionFrame_00664A54[];

// Layout of the execution buttons, as parts of the size of the frame or of a box.
extern float g_ExecutionBoxSpacing_006A5FF8;  // gap between two boxes, in box sizes
extern float g_ExecutionBoxOffsetX_006A5FFC;
extern float g_ExecutionBoxSize_006A6000;
extern float g_ExecutionBoxOffsetY_006A6004;  // in frame heights

extern CTextOverlay g_TextOverlayA_006B3FB8;
extern cAI_Manager_t g_AiManager_006E5F78;
extern float g_TimeStep_006ECE54;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern const char* g_ScriptCursor_0075B0E0;
extern int32_t g_HealthBarFlash_0075B354;  // (?) request, cleared when the health bar sees it
extern void* g_WeaponNubTexture_0075BF3C;
extern StdVector<RadarIcon_t*> g_RadarIcons_0075D07C;
extern bool g_NubAlphaRising_0075EF10;
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
}
// @abi 0x00427FF6 eax(ecx)
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x0053F310 void()
// @abi 0x0054CEB0 al(ecx,s0)
// @abi 0x0054D2D0 eax(s0,s1)
// @abi 0x0054D3D0 void(ecx,s0,s1)
// @abi 0x0054D450 void(ecx,s0,s1,s2)
// @abi 0x0054D4B0 void(ecx,s0,s1,s2,s3)
// @abi 0x0054D520 void(s0,s1,s2,s3:2)
// @abi 0x0054DBA0 eax(ecx,s0)
// @abi 0x0054DC60 void(ecx,s0)
// @abi 0x0054DE80 eax(s0)
// @abi 0x0054F4C0 void(ecx,s0)
// @abi 0x00556240 eax(ecx)
// @abi 0x00556260 st0(ecx)
// @abi 0x005577A0 void(ecx,s0)
// @abi 0x00557900 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x0055AC10 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
// @abi 0x0055ACA0 void(ecx,s0,s1,s2,s3)
// @abi 0x0055ACE0 void(ecx,s0)
// @abi 0x0056ABD0 eax(ecx)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x0058A0E0 void(ecx,s0)
// @abi 0x00594D60 eax()
// @abi 0x005981B0 eax(ecx)
// @abi 0x005FDB40 void(ecx)

// ---- Script map icons ---------------------------------------------------------------------------

// Turns a script map icon.
// @fn 0x0054DF40 void(s0,s1)
extern "C" void RadarIcon_SetDirection_0054DF40(const char* name, const float* direction)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        for (int32_t i = 0; i < 4; i++) {
            icon->direction[i] = direction[i];
        }
    }
}

// Gives a script map icon one of the map colours. For an unknown colour the original stores
// whatever was on the stack.
// @fn 0x0054DF70 void(s0,s1)
extern "C" void RadarIcon_SetColour_0054DF70(const char* name, int32_t colourId)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        uint32_t colour;
        Map_GetColourById_0054D2D0(colourId, (uint8_t*)&colour);
        icon->colour = colour;
    }
}

// Moves a script map icon to a position in this many seconds.
// @fn 0x0054DFB0 void(s0,s1,s2)
extern "C" void RadarIcon_MoveTo_0054DFB0(const char* name, const float* position, float seconds)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        RadarIcon_t_MoveTo_0054D3D0(icon, position, seconds);
    }
}

// True if the icon exists and does not move.
// @fn 0x0054DFE0 al(s0)
extern "C" bool RadarIcon_IsStill_0054DFE0(const char* name)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    return icon != nullptr && icon->mode == 0;
}

// Lets a script map icon wander around a point.
// @fn 0x0054E000 void(s0,s1,s2,s3)
extern "C" void RadarIcon_Wander_0054E000(const char* name, const float* centre, float radius, float speed)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        RadarIcon_t_StartWander_0054D450(icon, centre, radius, speed);
    }
}

// Lets a script map icon go back and forth between two points. StartPatrol ignores the fourth argument.
// @fn 0x0054E030 void(s0,s1,s2,s3,s4)
extern "C" void RadarIcon_Patrol_0054E030(const char* name, const float* a, const float* b, float unused, float speed)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        RadarIcon_t_StartPatrol_0054D4B0(icon, a, b, unused, speed);
    }
}

static uint32_t NumRadarIcons()
{
    if (g_RadarIcons_0075D07C.first == nullptr) {
        return 0;
    }
    return (uint32_t)(g_RadarIcons_0075D07C.last - g_RadarIcons_0075D07C.first);
}

// @fn 0x0054E070 void(s0)
extern "C" void RadarIcon_DrawAll_0054E070(void* map)
{
    for (uint32_t i = 0; i < NumRadarIcons(); i++) {
        RadarIcon_t_Draw_0054DC60(g_RadarIcons_0075D07C.first[i], map);
    }
}

// @fn 0x0054F600 void(s0)
extern "C" void RadarIcon_UpdateAll_0054F600(float seconds)
{
    float elapsedMs = (float)(seconds * 1000.0);
    for (uint32_t i = 0; i < NumRadarIcons(); i++) {
        RadarIcon_t_Update_0054F4C0(g_RadarIcons_0075D07C.first[i], (int32_t)elapsedMs);
    }
}

// Adds a script map icon with this name.
// @fn 0x0054FD10 void(s0)
extern "C" void RadarIcon_Create_0054FD10(const char* name)
{
    RadarIcon_t* icon = (RadarIcon_t*)Mem_Alloc_00580ED0(sizeof(RadarIcon_t));
    if (icon != nullptr) {
        icon = RadarIcon_t_Ctor_0054DBA0(icon, name);
    }
    VectorPushBack4_004ACA20(&g_RadarIcons_0075D07C, &icon);
}

// ---- Sorting the map blips (parts of std::sort) -------------------------------------------------

static void SwapBlips(MapBlip* a, MapBlip* b)
{
    MapBlip old = *b;
    *b = *a;
    *a = old;
}

// Puts three blips in order.
// @fn 0x0054E0B0 void(s0,s1,s2)
extern "C" void Map_BlipMed3_0054E0B0(MapBlip* first, MapBlip* middle, MapBlip* last)
{
    if (Map_CompareBlips_0054CEB0(middle, first)) {
        SwapBlips(first, middle);
    }
    if (Map_CompareBlips_0054CEB0(last, middle)) {
        SwapBlips(middle, last);
    }
    if (Map_CompareBlips_0054CEB0(middle, first)) {
        SwapBlips(first, middle);
    }
}

// Fills the hole in a heap of `count` blips from below, then puts `value` in its place.
// @fn 0x0054E130 void(s0,s1,s2,s3:2)
extern "C" void Map_BlipAdjustHeap_0054E130(MapBlip* blips, int32_t hole, int32_t count, MapBlip value)
{
    int32_t top = hole;
    int32_t child = 2 * hole + 2;
    while (child < count) {
        if (Map_CompareBlips_0054CEB0(&blips[child], &blips[child - 1])) {
            child--;
        }
        blips[hole] = blips[child];
        hole = child;
        child = 2 * child + 2;
    }
    if (child == count) {  // only a left child
        blips[hole] = blips[count - 1];
        hole = count - 1;
    }
    Map_BlipPushHeap_0054D520(blips, hole, top, value);
}

// @fn 0x0054F470 void(s0,s1)
extern "C" void Map_BlipMakeHeap_0054F470(MapBlip* first, MapBlip* last)
{
    int32_t count = (int32_t)(last - first);
    for (int32_t hole = count / 2; hole > 0;) {
        hole--;
        Map_BlipAdjustHeap_0054E130(first, hole, count, first[hole]);
    }
}

// @fn 0x0054FA40 void(s0,s1)
extern "C" void Map_BlipSortHeap_0054FA40(MapBlip* first, MapBlip* last)
{
    for (int32_t count = (int32_t)(last - first); count > 1; count--) {
        MapBlip value = first[count - 1];
        first[count - 1] = first[0];
        Map_BlipAdjustHeap_0054E130(first, 0, count - 1, value);
    }
}

// ---- Weapon swapper -----------------------------------------------------------------------------

// @fn 0x005553A0 void(ecx,s0,s1:b,s2:b,s3:b,s4:b)
extern "C" void WeaponSlotColours_t_SetColour_005553A0(WeaponSlotColours_t* self, int32_t slot, uint8_t r, uint8_t g,
                                                       uint8_t b, uint8_t a)
{
    self->colours[slot] = (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16 | (uint32_t)a << 24;
}

// @fn 0x00555400 void(ecx)
extern "C" void WeaponSwapper_LoadNubTexture_00555400(WeaponSwapper* self)
{
    if (self->nubTexture == nullptr) {
        self->nubTexture = g_WeaponNubTexture_0075BF3C;
    }
}

// Gives the offset of the left bank; leaves `offset` alone for the other one.
// @fn 0x00555410 void(ecx,s0)
extern "C" void WeaponSwapper_GetBankOffset_00555410(WeaponSwapper* self, float* offset)
{
    if (self->leftBank == 1) {
        const float* bankOffset = WeaponSwapperLayout_t_GetLeftBankOffset_00556240(self->layout);
        offset[0] = bankOffset[0];
        offset[1] = bankOffset[1];
    }
}

// Moves a rectangle by the position of the whole swapper.
// @fn 0x00555430 void(ecx,s0)
extern "C" void WeaponSwapper_AddLayoutPosition_00555430(WeaponSwapper* self, float* rect)
{
    // ReturnThis: the position is the first member of the layout.
    const Vec4 position = *(const Vec4*)ReturnThis_0056ABD0(self->layout);
    rect[0] = rect[0] + position.x;
    rect[1] = rect[1] + position.y;
}

// Lets the alpha of the nub go up and down between 0 and 255.
// @fn 0x00555720 void(ecx)
extern "C" void WeaponSwapper_UpdateNubAlpha_00555720(WeaponSwapper* self)
{
    float timeStep = g_TimeStep_006ECE54;
    float step = (float)((double)WeaponSwapperLayout_t_GetNubAlphaFreq_00556260(self->layout) * 255.0 * timeStep);
    if (g_NubAlphaRising_0075EF10) {
        double alpha = (double)self->nubAlpha + step;
        if (alpha > 255.0) {
            g_NubAlphaRising_0075EF10 = false;
            self->nubAlpha = 255.0f;
        } else {
            self->nubAlpha = (float)alpha;
        }
    } else if (self->nubAlpha < step) {
        g_NubAlphaRising_0075EF10 = true;
        self->nubAlpha = 0.0f;
    } else {
        self->nubAlpha = self->nubAlpha - step;
    }
}

// @fn 0x00556290 eax(ecx,s0)
extern "C" void* WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(WeaponSwapperLayout_t* self, int32_t index)
{
    return self->nextSwivelAnims + index * 0x18;  // KeyFrameAnim_t
}

// ---- Health bar ---------------------------------------------------------------------------------

// 1 while a hunter sees the player, 2 once after a request, else 0.
// @fn 0x00556780 eax()
extern "C" int32_t GetHealthBarState_00556780()
{
    if (cAI_Manager_t_IsPlayerSpotted_00427FF6(&g_AiManager_006E5F78) != 0) {
        return 1;
    }
    if (g_HealthBarFlash_0075B354 != 0) {
        g_HealthBarFlash_0075B354 = 0;
        return 2;
    }
    return 0;
}

// ---- One button of an execution -----------------------------------------------------------------

// Shows the next picture of the button every 100 ms, in animation states 1 and 2.
// @fn 0x005575E0 void(ecx)
extern "C" void ExecutionBox_AdvanceFrame_005575E0(neo_ExecutionBox* self)
{
    if (self->animState < 1 || self->animState >= 3) {
        return;
    }
    uint32_t now = g_GameTimeMs_006ECE6C;
    if (now - self->frameTime <= kExecutionBoxFrameMs) {
        return;
    }
    self->frameTime = now;
    if (self->frame < self->frameCount - 1) {
        self->frame++;
    } else {
        self->frame = 0;
    }
}

// @fn 0x00557660 void(ecx)
extern "C" void ExecutionBox_StartFade_00557660(neo_ExecutionBox* self)
{
    if (!self->fading) {
        self->fadeStartTime = g_GameTimeMs_006ECE6C;
        self->fading = true;
    }
}

// @fn 0x00434C1D void(ecx)
extern "C" void ExecutionBox_StopFade_00434C1D(neo_ExecutionBox* self)
{
    self->fading = false;
    self->alpha = 255;
}

// Fades the button out in about half a second while it grows by 8% of its size per call.
// @fn 0x005576A0 void(ecx)
extern "C" void ExecutionBox_UpdateFade_005576A0(neo_ExecutionBox* self)
{
    int32_t alpha = 255 - (int32_t)(g_GameTimeMs_006ECE6C - self->fadeStartTime) / 2;
    self->currentWidth = (float)(self->currentWidth + self->width * 0.08);
    self->alpha = alpha;
    self->currentHeight = (float)(self->height * 0.08 + self->currentHeight);
    if (alpha <= 0) {
        self->fading = false;
        self->animState = kExecutionBoxFadedOut;
        self->alpha = 0;
    }
}

// The state only goes up, and state 7 is kept.
// @fn 0x005578E0 void(ecx,s0)
extern "C" void ExecutionBox_RaiseState_005578E0(neo_ExecutionBox* self, int32_t state)
{
    if (state >= self->state && self->state != kExecutionBoxFinished) {
        self->state = state;
    }
}

// ---- The row of execution buttons ---------------------------------------------------------------

// @fn 0x00557FD0 eax(ecx,s0,s1,s2,s3,s4,s5,s6)
extern "C" neo_ExecutionFrame* ExecutionFrame_Ctor_00557FD0(neo_ExecutionFrame* self, float x, float y, float width,
                                                            float height, int32_t red, int32_t green, int32_t blue)
{
    HudItem_CtorRectColour_0055AC10(self, x, y, width, height, red, green, blue);
    self->vtable = (void**)vt_neo_ExecutionFrame_00664A54;
    for (int32_t i = 0; i < kNumExecutionBoxes; i++) {
        neo_ExecutionBox* box = (neo_ExecutionBox*)Mem_Alloc_00580ED0(sizeof(neo_ExecutionBox));
        if (box != nullptr) {
            box = ExecutionBox_Ctor_00557900(box, 0.0f, 0.0f, 0.0f, 0.0f, 255, 255, 255);
        }
        self->boxes[i] = box;
        box->visible = false;  // the original does not check for null here either
    }
    self->glitchMode = 0;
    return self;
}

// @fn 0x00558080 void(ecx)
extern "C" void ExecutionFrame_Dtor_00558080(neo_ExecutionFrame* self)
{
    self->vtable = (void**)vt_neo_ExecutionFrame_00664A54;
    for (int32_t i = 0; i < kNumExecutionBoxes; i++) {
        void* box = self->boxes[i];
        if (box != nullptr) {
            CallThis<void>(VFUNC(box, 0x0), box, 1);  // delete
        }
        self->boxes[i] = nullptr;
    }
    self->boxCount = 0;
    self->vtable = (void**)vt_neo_HudItem_00664854;
    String_t_Dtor_005FDB40((String_t*)&self->text);
}

// Sets how many buttons the execution has. False if that is more than there are boxes.
// @fn 0x005580D0 al(ecx,s0)
extern "C" bool ExecutionFrame_SetBoxCount_005580D0(neo_ExecutionFrame* self, uint32_t count)
{
    if (count > kNumExecutionBoxes) {
        self->boxCount = kNumExecutionBoxes;
        return false;
    }
    self->boxCount = count;
    return true;
}

// Places the square boxes in a row, the last one at the right edge of this rectangle.
// @fn 0x00558100 void(ecx,s0,s1,s2,s3)
extern "C" void ExecutionFrame_LayoutBoxes_00558100(neo_ExecutionFrame* self, float x, float y, float width,
                                                    float height)
{
    float boxY = (float)((double)g_ExecutionBoxOffsetY_006A6004 * height + y);
    float size = g_ExecutionBoxSize_006A6000;
    float boxX = (float)((double)x + width - size + g_ExecutionBoxOffsetX_006A5FFC);
    for (int32_t i = kNumExecutionBoxes - 1; i >= 0; i--) {
        HudItem_SetRect_0055ACA0((neo_HudItem*)self->boxes[i], boxX, boxY, size, size);
        boxX = (float)((double)boxX - size - (double)g_ExecutionBoxSpacing_006A5FF8 * size);
    }
}

// @fn 0x005584C0 eax(ecx,s0)
extern "C" void* ExecutionFrame_GetBox_005584C0(neo_ExecutionFrame* self, uint32_t index)
{
    return self->boxes[index % kNumExecutionBoxes];
}

// @fn 0x005584E0 eax(ecx,s0:b)
extern "C" neo_ExecutionFrame* ExecutionFrame_ScalarDeletingDtor_005584E0(neo_ExecutionFrame* self, uint8_t flags)
{
    ExecutionFrame_Dtor_00558080(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Layout files -------------------------------------------------------------------------------

// Reads the next number of the text script.
static void ParseFloat(float* out)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", out);
    TextScript_SkipToken_0053F310();
}

// @fn 0x004349B8 void(s0)
extern "C" void ParseRect_004349B8(float* rect)
{
    ParseFloat(&rect[0]);
    ParseFloat(&rect[1]);
    ParseFloat(&rect[2]);
    ParseFloat(&rect[3]);
}

// Reads one animation key: the time comes first in the file, then offset and scale.
// @fn 0x00559590 void(s0)
extern "C" void ParseRectAndExtra_00559590(KeyFrame_t* key)
{
    ParseFloat(&key->time);
    ParseFloat(&key->offsetX);
    ParseFloat(&key->offsetY);
    ParseFloat(&key->scaleX);
    ParseFloat(&key->scaleY);
}

// ---- HUD manager --------------------------------------------------------------------------------

// The manager starts with its items, indexed by item id.
static neo_HudItem* GetItem(const HudManager_t* self, int32_t id)
{
    return ((neo_HudItem* const*)self)[id];
}

static void DrawItem(void* item)
{
    CallThis<void>(VFUNC(item, 0x4), item);
}

// Draws the active items, and the execution buttons once more during an execution or its tutorial.
// @fn 0x00559CE0 void(ecx,s0)
extern "C" void HudManager_t_Render_00559CE0(HudManager_t* self, int32_t drawItems)
{
    if (g_Paused_0078949C != 0) {
        return;
    }
    if (drawItems == 1 && self->visible) {
        for (int32_t i = 0; i < kNumActiveItems; i++) {
            if (self->activeItems[i] != nullptr) {
                DrawItem(self->activeItems[i]);
            }
        }
    }

    bool executing;
    if (g_Player_00789490 != nullptr) {
        executing = CPlayer_IsExecuting_005981B0(g_Player_00789490) != 0;
    } else {
        executing = ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved;
    }
    if (executing) {
        DrawItem(self->activeItems[kActiveItemExecutionFrame]);
    }
}

// Shows or hides one item. Id 300 means all of them except 5, 6 and the weapon swapper (11).
// @fn 0x00559DA0 void(ecx,s0,s1:b)
extern "C" void HudManager_t_SetItemVisible_00559DA0(HudManager_t* self, int32_t id, uint8_t visible)
{
    if (id == kAllHudItems) {
        HudManager_t_SetItemVisible_00559DA0(self, 2, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 0, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 3, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 4, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 1, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 8, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 9, visible);
        HudManager_t_SetItemVisible_00559DA0(self, 10, visible);
        id = 12;
    }
    neo_HudItem* item = GetItem(self, id);
    if (item != nullptr) {
        AT(uint8_t, item, 0x4) = visible;  // visible, stored as passed
    }
}

// Starts or stops the blinking of one item. Id 300 means the same items as above, without the
// execution buttons (12).
// @fn 0x00559E20 void(ecx,s0,s1)
extern "C" void HudManager_t_SetItemBlinking_00559E20(HudManager_t* self, int32_t id, int32_t blinking)
{
    if (id == kAllHudItems) {
        HudManager_t_SetItemBlinking_00559E20(self, 2, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 0, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 3, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 4, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 1, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 8, blinking);
        HudManager_t_SetItemBlinking_00559E20(self, 9, blinking);
        id = 10;
    }
    neo_HudItem* item = GetItem(self, id);
    if (item != nullptr) {
        AT(uint8_t, item, 0x5) = (uint8_t)blinking;  // blinking, stored as passed
    }
}

// @fn 0x00559E90 void(ecx,s0,s1)
extern "C" void HudManager_t_SetItemText_00559E90(HudManager_t* self, int32_t id, const String_t* text)
{
    neo_HudItem* item = GetItem(self, id);
    if (item != nullptr) {
        HudItem_SetText_0055ACE0(item, text);
    }
}

// @fn 0x00559EB0 al(ecx,s0)
extern "C" bool HudManager_t_IsItemBlinking_00559EB0(HudManager_t* self, int32_t id)
{
    neo_HudItem* item = GetItem(self, id);
    return item != nullptr && item->blinking;
}

// @fn 0x00559ED0 al(ecx,s0)
extern "C" bool HudManager_t_IsItemActive_00559ED0(HudManager_t* self, int32_t id)
{
    neo_HudItem* item = GetItem(self, id);
    return item != nullptr && item->active;
}

// Shows a button of the execution. The row is aligned to the right, so with fewer buttons than
// boxes the first ones stay unused. Always true.
// @fn 0x0055A200 al(ecx,s0,s1)
extern "C" bool HudManager_t_ShowExecutionButton_0055A200(HudManager_t* self, int32_t index, int32_t button)
{
    neo_ExecutionFrame* frame = (neo_ExecutionFrame*)self->activeItems[kActiveItemExecutionFrame];
    if (g_TextOverlayA_006B3FB8.isActive != 0) {
        g_TextOverlayA_006B3FB8.isActive = 0;
        CTextOverlay_SetPriority_0058A0E0(&g_TextOverlayA_006B3FB8, 0);
    }
    uint32_t box = (uint32_t)index - frame->boxCount + kNumExecutionBoxes;
    ExecutionBox_SetButton_005577A0((neo_ExecutionBox*)ExecutionFrame_GetBox_005584C0(frame, box), button);
    ((neo_ExecutionBox*)ExecutionFrame_GetBox_005584C0(frame, box))->visible = true;
    frame->active = true;
    return true;
}
