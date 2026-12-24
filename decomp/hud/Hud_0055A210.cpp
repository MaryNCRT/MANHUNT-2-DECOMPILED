// HUD: the manager of all HUD items, text and blinking of an item, the inventory status, the free
// aim reticles, the balance mini game (QTE), the curve shown while throwing a lure, and the
// start-up and exit code of the map.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CPlayerTypeData.h"
#include "mh2/classes/CWeapon.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InvSlotColour_t.h"
#include "mh2/classes/InventorySlot_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WeaponSlotColours_t.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_ExecutionFrame.h"
#include "mh2/classes/neo_HudItem.h"
#include "mh2/classes/neo_InvStatus.h"

enum {
    kNumExecutionBoxes = 15,
    kNumHudItems = 13,
    kAllHudItems = 300,
    kActiveItemRadar = 2,
    kActiveItemExecutionFrame = 12,

    kDifficultyHardcore = 1,

    kTextAlignLeft = 0,
    kTextAlignRight = 1,

    kGunClass = 3,
    kNumSwapperAnims = 8,

    kQteFailed = 4,

    kNumLureSegments = 18,
    kNumMapNodes = 128,
    kNumNoises = 16,
};

template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// One corner of the lure curve's ribbon.
struct LureVertex {
    float u, v;
    uint32_t colour;
    float x, y, z;
};
MH2_SIZE(LureVertex, 0x18);

// Rectangles that map a part of a level to the radar picture.
struct MapNode {
    float values[8];
    uint8_t unk_20[4];
};
MH2_SIZE(MapNode, 0x24);

extern "C" {
void* ExecutionFrame_GetBox_005584C0(neo_ExecutionFrame* self, uint32_t index);
void ExecutionBox_Reset_00557710(neo_ExecutionBox* self);
void ExecutionBox_RaiseState_005578E0(neo_ExecutionBox* self, int32_t state);
void HudManager_t_CreateItems_00559640(HudManager_t* self);
void HudManager_t_SetItemVisible_00559DA0(HudManager_t* self, int32_t id, uint8_t visible);
void HudManager_t_SetItemBlinking_00559E20(HudManager_t* self, int32_t id, int32_t blinking);
void HudManager_t_ClearActiveItems_00559F00(HudManager_t* self);
void HudManager_t_ApplyLayout_00559F30(HudManager_t* self);
int32_t SaveProfile_t_GetDifficulty_00547CC0();
void* HudItem_CtorRect_0055AB80(neo_HudItem* self, float x, float y, float width, float height);
void InvSlotColour_t_Set_0055B6B0(InvSlotColour_t* self, int32_t slot, int32_t red, int32_t green, int32_t blue,
                                  int32_t alpha);
word_t InvStatus_GetSelectedInventorySlot_0054C1A0();
int32_t CWeapon_GetClass_00603490(CWeapon* self);
WeaponSlotColours_t* WeaponSlotColours_t_GetInstance_00434CC0();
void WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t* self, uint32_t* colour, int32_t slot);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void String_t_Dtor_005FDB40(String_t* self);
float GetTextWidth8_005440E0(const char* text, float scale, int32_t font, bool scaleForLanguage);
void Mem_Free_00580EF0(void* memory);
Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);
void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix);
void LureTrajectory_t_Reset_005FC5D0(LureTrajectory_t* self);
Vec4* RotateVecByQuat_005FC610(Vec4* out, const Quat* rotation, const Vec4* v);
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
void Vec3_Scale_0060D860(Vec4* out, const Vec4* v, float scale);
void StaticDtorMapNodes_00636660();
void StaticDtorMapNoises_00636670();
void StaticDtorHudManager_00636840();

extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t vt_neo_InvStatus_00664F0C[];

extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_GameTimeMs_006ECE6C;
extern TextureManager_t g_TextureManager_0075BDB8;
extern StdVector<RadarIcon_t*> g_RadarIcons_0075D07C;
extern Vec2 g_NoisePositions_0075D0D0[kNumNoises];
extern MapNode g_MapNodes_0075D294[kNumMapNodes];
extern HudManager_t g_HudManager_0075F058;
extern uint32_t g_HudManagerGuard_0075F0C4;  // bit 0: constructed
extern float g_HudScale_0075F0CC;
extern float g_HudScaleInverse_0075F0D0;
extern CPlayer* g_Player_00789490;
extern Texture_t* g_LureCurveTexture_007970A0;
extern Texture_t* g_LureTargetTexture_007970A4;

// Textures of the free aim reticles, by type.
extern void* g_ReticleTexture_0075C0EC;
extern void* g_ReticleTexture_0075C0F0;
extern void* g_ReticleTexture_0075C0F4;
extern void* g_ReticleTexture_0075C0F8;
extern void* g_ReticleTexture_0075C0FC;
extern void* g_ReticleTexture_0075C100;
}
// @abi 0x005584C0 eax(ecx,s0)
// @abi 0x00557710 void(ecx)
// @abi 0x005578E0 void(ecx,s0)
// @abi 0x00559640 void(ecx)
// @abi 0x00559DA0 void(ecx,s0,s1:b)
// @abi 0x00559E20 void(ecx,s0,s1)
// @abi 0x00559F00 void(ecx)
// @abi 0x00559F30 void(ecx)
// @abi 0x00547CC0 eax()
// @abi 0x0055AB80 eax(ecx,s0,s1,s2,s3)
// @abi 0x0055B6B0 void(ecx,s0,s1,s2,s3,s4)
// @abi 0x0054C1A0 eax()
// @abi 0x00603490 eax(ecx)
// @abi 0x00434CC0 eax()
// @abi 0x005553D0 void(ecx,s0,s1)
// @abi 0x005FDD40 eax(ecx,s0)
// @abi 0x005FDB40 void(ecx)
// @abi 0x005440E0 st0(s0,s1,s2,s3:b)
// @abi 0x00580EF0 void(s0)
// @abi 0x00569630 eax(ecx,s0)
// @abi 0x005804B0 void(s0,s1,s2,s3)
// @abi 0x005FC5D0 void(ecx)
// @abi 0x005FC610 eax(s0,s1,s2)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)

static void ClearFloats(void* object, uint32_t byteOffset, int32_t count)
{
    float* values = &AT(float, object, byteOffset);
    for (int32_t i = 0; i < count; i++) {
        values[i] = 0.0f;
    }
}

static float GameTimeSeconds()
{
    return (float)((double)g_GameTimeMs_006ECE6C / 1000.0);
}

// ---- HUD manager --------------------------------------------------------------------------------

// Hides one button of the execution. Always true.
// @fn 0x0055A210 al(ecx,s0)
extern "C" bool HudManager_t_HideExecutionButton_0055A210(HudManager_t* self, uint32_t box)
{
    neo_ExecutionFrame* frame = (neo_ExecutionFrame*)self->activeItems[kActiveItemExecutionFrame];
    ((neo_ExecutionBox*)ExecutionFrame_GetBox_005584C0(frame, box))->visible = false;
    return true;
}

// Hides and resets all buttons of the execution. Always true.
// @fn 0x0055A220 al(ecx)
extern "C" bool HudManager_t_ResetExecutionButtons_0055A220(HudManager_t* self)
{
    neo_ExecutionFrame* frame = (neo_ExecutionFrame*)self->activeItems[kActiveItemExecutionFrame];
    for (int32_t i = 0; i < kNumExecutionBoxes; i++) {
        ((neo_ExecutionBox*)frame->boxes[i])->visible = false;
        ExecutionBox_Reset_00557710((neo_ExecutionBox*)frame->boxes[i]);
    }
    frame->active = false;
    return true;
}

// Moves a button of the execution on to a later state. The row is aligned to the right.
// Always true.
// @fn 0x0055A230 al(ecx,s0,s1)
extern "C" bool HudManager_t_SetExecutionButtonState_0055A230(HudManager_t* self, int32_t index, int32_t state)
{
    neo_ExecutionFrame* frame = (neo_ExecutionFrame*)self->activeItems[kActiveItemExecutionFrame];
    uint32_t box = (uint32_t)index - frame->boxCount + kNumExecutionBoxes;
    ExecutionBox_RaiseState_005578E0((neo_ExecutionBox*)ExecutionFrame_GetBox_005584C0(frame, box), state);
    return true;
}

// @fn 0x0055A240 eax(ecx)
extern "C" HudManager_t* HudManager_t_Ctor_0055A240(HudManager_t* self)
{
    self->created = false;
    self->visible = true;
    void** items = (void**)self;
    for (int32_t i = 0; i < kNumHudItems; i++) {
        items[i] = nullptr;
    }
    HudManager_t_ClearActiveItems_00559F00(self);
    return self;
}

// The one HUD manager; the first call constructs it and creates its items.
// @fn 0x0041CD6C eax()
extern "C" HudManager_t* HudManager_t_GetInstance_0041CD6C()
{
    if (!(g_HudManagerGuard_0075F0C4 & 1)) {
        g_HudManagerGuard_0075F0C4 |= 1;
        HudManager_t_Ctor_0055A240(&g_HudManager_0075F058);
        atexit(StaticDtorHudManager_00636840);
    }
    if (!g_HudManager_0075F058.created) {
        g_HudManager_0075F058.created = true;
        HudManager_t_CreateItems_00559640(&g_HudManager_0075F058);
    }
    return &g_HudManager_0075F058;
}

// Lays the items out; there is no radar on the hardcore difficulty.
// @fn 0x0055A2F0 void(ecx)
extern "C" void HudManager_t_ApplyDifficultyLayout_0055A2F0(HudManager_t* self)
{
    if (SaveProfile_t_GetDifficulty_00547CC0() != 0
        && SaveProfile_t_GetDifficulty_00547CC0() == kDifficultyHardcore) {
        HudManager_t_ApplyLayout_00559F30(self);
        ((neo_HudItem*)self->activeItems[kActiveItemRadar])->visible = false;
    } else {
        HudManager_t_ApplyLayout_00559F30(self);
    }
}

// Shows everything without blinking, except the health bars of other characters.
// @fn 0x0055A320 void(ecx)
extern "C" void HudManager_t_Reset_0055A320(HudManager_t* self)
{
    ((neo_HudItem*)self->healthBar1)->entity = nullptr;
    ((neo_HudItem*)self->healthBar1)->visible = false;
    ((neo_HudItem*)self->healthBar2)->entity = nullptr;
    ((neo_HudItem*)self->healthBar2)->visible = false;
    HudManager_t_SetItemVisible_00559DA0(self, kAllHudItems, 1);
    HudManager_t_SetItemBlinking_00559E20(self, kAllHudItems, 0);
    self->visible = true;
    HudManager_t_ApplyDifficultyLayout_0055A2F0(self);
}

// Deletes the HUD items when the game exits.
// @fn 0x00636840 void()
extern "C" void StaticDtorHudManager_00636840()
{
    void** items = (void**)&g_HudManager_0075F058;
    for (int32_t i = 0; i < kNumHudItems; i++) {
        void* item = items[i];
        if (item != nullptr) {
            CallThis<void*>(VFUNC(item, 0x0), item, (int32_t)1);
        }
    }
}

// ---- HUD items ----------------------------------------------------------------------------------

// Only the offsets, the scale and the animations are cleared; the rectangles keep their contents.
// @fn 0x0055A370 eax(ecx)
extern "C" WeaponSwapperLayout_t* WeaponSwapperLayout_t_Ctor_0055A370(WeaponSwapperLayout_t* self)
{
    self->leftBankOffset[0] = 0.0f;
    self->leftBankOffset[1] = 0.0f;
    self->waitScale[0] = 0.0f;
    self->waitScale[1] = 0.0f;
    // the current, next, scale-in and scale-out animations, two of each
    KeyFrameAnim_t* anims = (KeyFrameAnim_t*)self->currentSwivelAnims;
    for (int32_t i = 0; i < kNumSwapperAnims; i++) {
        anims[i].duration = 0.0f;
        anims[i].sorted = false;
        anims[i].begin = nullptr;
        anims[i].end = nullptr;
        anims[i].capacity = nullptr;
    }
    return self;
}

// Sets the text of an item. Text aligned to the right starts its own width further left.
// @fn 0x0055ACE0 void(ecx,s0)
extern "C" void HudItem_SetText_0055ACE0(neo_HudItem* self, const String_t* text)
{
    String_t_AssignString_005FDD40((String_t*)&self->text, text);
    if (self->textAlign == kTextAlignLeft) {
        self->textOffsetX = 0.0f;
    } else if (self->textAlign == kTextAlignRight) {
        self->textOffsetX = -GetTextWidth8_005440E0(self->text, self->textScale, 1, false);
    }
}

// True if the item is to be drawn in this frame. A blinking item is shown for 0.2 s and hidden
// for 0.2 s, even when it is not visible otherwise.
// @fn 0x0055AD50 al(ecx)
extern "C" bool HudItem_ShouldDraw_0055AD50(neo_HudItem* self)
{
    if (!self->blinking) {
        return self->visible;
    }
    float elapsed = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    float timer = self->blinkTimer + elapsed;
    self->blinkTimer = timer;
    if (timer < 0.2f) {
        return true;
    }
    if (!((double)timer < 0.4)) {
        self->blinkTimer = 0.0f;
    }
    return false;
}

static uint8_t AddGlow(uint8_t channel, uint16_t glow)
{
    uint16_t sum = (uint16_t)(channel + glow);
    return sum > 0xFF ? 0xFF : (uint8_t)sum;
}

// Brightens a colour by the glow of the slot; alpha stays as it is. Returns out.
// @fn 0x0055AF60 eax(ecx,s0,s1)
extern "C" uint8_t* InventorySlot_t_AddGlow_0055AF60(InventorySlot_t* self, uint8_t* out, uint32_t colour)
{
    uint16_t glow = (uint16_t)self->glow;
    out[0] = AddGlow((uint8_t)colour, glow);
    out[1] = AddGlow((uint8_t)(colour >> 8), glow);
    uint8_t third = AddGlow((uint8_t)(colour >> 16), glow);
    bool glowing = self->glow != 0;
    out[3] = (uint8_t)(colour >> 24);
    self->glowing = glowing;
    out[2] = third;
    return out;
}

// False for the weapon types whose icon needs a rectangle of its own.
// @fn 0x0055B610 eax(s0)
extern "C" int32_t InventorySelector_UsesDefaultIconRect_0055B610(int32_t weaponType)
{
    switch (weaponType) {
    case 0x1E:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x27:
    case 0x2E:
    case 0x2F:
    case 0x31:
    case 0x32:
    case 0x34:
    case 0x72:
    case 0x73:
    case 0x74:
    case 0x7B:
    case 0x7C:
    case 0x83:
    case 0x89:
        return 0;
    default:
        return 1;
    }
}

// @fn 0x0055B6E0 eax(ecx,s0,s1,s2,s3)
extern "C" neo_InvStatus* InvStatus_Ctor_0055B6E0(neo_InvStatus* self, float x, float y, float width, float height)
{
    HudItem_CtorRect_0055AB80(self, x, y, width, height);
    InvSlotColour_t* colours = self->slotColours;
    self->vtable = (void**)vt_neo_InvStatus_00664F0C;
    AT(int32_t, self, 0xE4) = 0;
    InvSlotColour_t_Set_0055B6B0(&colours[0], 1, 125, 28, 0, 255);
    InvSlotColour_t_Set_0055B6B0(&colours[1], 2, 117, 136, 167, 255);
    InvSlotColour_t_Set_0055B6B0(&colours[2], 3, 38, 122, 31, 255);
    InvSlotColour_t_Set_0055B6B0(&colours[3], 4, 240, 200, 115, 255);
    AT(int32_t, self, 0xCC) = 0;
    return self;
}

// True if the selected inventory slot of the player holds a gun.
// @fn 0x0055B7C0 al()
extern "C" bool InvStatus_IsSelectedWeaponGun_0055B7C0()
{
    word_t slot = InvStatus_GetSelectedInventorySlot_0054C1A0();
    void* item = ((CInventory*)g_Player_00789490->inventory)->slots[slot];
    if (item == nullptr) {
        return false;
    }
    CWeapon* weapon = AT(CWeapon*, item, 0x204);
    return weapon != nullptr && CWeapon_GetClass_00603490(weapon) == kGunClass;
}

// Gets the colour of the selected inventory slot; the first two slots share one.
// @fn 0x0055B800 void(s0,s1,s2,s3)
extern "C" void InvStatus_GetSelectedSlotColour_0055B800(int32_t* red, int32_t* green, int32_t* blue, int32_t* alpha)
{
    int32_t colourSlot = 0;
    switch (InvStatus_GetSelectedInventorySlot_0054C1A0()) {
    case 0:
    case 1:
        colourSlot = 1;
        break;
    case 2:
        colourSlot = 2;
        break;
    case 3:
        colourSlot = 3;
        break;
    case 4:
        colourSlot = 4;
        break;
    }
    uint32_t colour;
    WeaponSlotColours_t_GetColour_005553D0(WeaponSlotColours_t_GetInstance_00434CC0(), &colour, colourSlot);
    *red = (int32_t)(colour & 0xFF);
    *green = (int32_t)((colour >> 8) & 0xFF);
    *blue = (int32_t)((colour >> 16) & 0xFF);
    *alpha = (int32_t)(colour >> 24);
}

// @fn 0x00566030 eax(ecx,s0:b)
extern "C" neo_HudItem* HudItem_ScalarDeletingDtor_00566030(neo_HudItem* self, uint8_t flags)
{
    self->vtable = (void**)vt_neo_HudItem_00664854;
    String_t_Dtor_005FDB40((String_t*)&self->text);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Free aim -----------------------------------------------------------------------------------

// Starts to blend the reticle in: how long that takes, and the scale it starts from.
// @fn 0x00592460 void(ecx,s0,s1)
extern "C" void FreeAim_t_StartBlend_00592460(FreeAim_t* self, float seconds, float startScale)
{
    self->blend = 0.0f;
    self->blendStart = GameTimeSeconds();
    self->blendTime = seconds;
    self->blendStartScale = startScale;
}

// Adds a reticle to draw in this frame. Nothing checks that there is room for it.
// @fn 0x005924B0 void(ecx,s0,s1,s2)
extern "C" void FreeAim_t_AddReticle_005924B0(FreeAim_t* self, int32_t type, float scale, int32_t colour)
{
    self->reticleType[self->reticleCount] = type;
    self->reticleColour[self->reticleCount] = colour;
    if (type == 2) {
        scale = (float)(scale * 2.5);
    } else if (type == 0 || type == 1) {
        scale = (float)((double)scale * 1.3f);
    } else if (type == 4) {
        scale = (float)(scale * 0.5);
    }
    self->reticleScale[self->reticleCount] = scale;
    self->reticleCount++;
}

// @fn 0x00592540 void(ecx)
extern "C" void FreeAim_t_Init_00592540(FreeAim_t* self)
{
    self->reticleTextures[0] = g_ReticleTexture_0075C0F4;
    self->reticleTextures[1] = g_ReticleTexture_0075C0EC;
    self->reticleTextures[2] = g_ReticleTexture_0075C0F0;
    self->reticleTextures[3] = g_ReticleTexture_0075C0F8;
    self->reticleTextures[4] = g_ReticleTexture_0075C0FC;
    self->reticleTextures[5] = g_ReticleTexture_0075C100;
    self->direction.x = 1.0f;
    self->direction.y = 0.0f;
    self->direction.z = 0.0f;
    AT(float, self, 0xC) = 0.0f;
    self->reticleCount = 0;
    self->rotation = 0.0f;
    self->playerFading = false;
    self->pulseTime = 0.0f;
    self->target = nullptr;
    AT(bool, self, 0x95) = true;
    self->blend = 1.0f;
    AT(bool, self, 0x96) = true;
    self->playerFaded = false;
    AT(bool, self, 0x94) = false;
    AT(float, self, 0x28) = 0.0f;
    AT(float, self, 0x24) = 0.0f;
    AT(float, self, 0x20) = 0.0f;
}

// Starts to fade the player to nearly transparent, or back to opaque, if that is a change.
// @fn 0x0042D516 void(ecx,s0:b)
extern "C" void FreeAim_t_SetPlayerFaded_0042D516(FreeAim_t* self, uint8_t faded)
{
    // a plain byte: the caller may pass any non-zero value, and it is stored as it is
    uint8_t wasFaded = AT(uint8_t, self, 0xC3);
    if ((wasFaded != 0) == (faded != 0)) {
        return;
    }
    AT(uint8_t, self, 0xC3) = faded;
    uint8_t fromAlpha = AT(uint8_t, g_Player_00789490, 0xF8);  // low byte of fadeAlpha
    uint8_t toAlpha = faded != 0 ? 0x30 : 0xFF;
    self->playerFadeFrom = fromAlpha;
    self->playerFadeTo = toAlpha;
    if (toAlpha == fromAlpha) {
        self->playerFading = false;
    } else {
        self->playerFading = true;
        self->playerFadeStart = GameTimeSeconds();
    }
}

// Transforms one point by a matrix. Returns out.
// @fn 0x00592AB0 eax(ecx,s0,s1)
extern "C" Vec4* TransformPoint_00592AB0(const Vec4* self, Vec4* out, const Matrix* matrix)
{
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
    TransformPoints_005804B0(out, self, 1, matrix);
    return out;
}

// Only the vectors are cleared here, Init does the rest.
// @fn 0x00592AE0 eax(ecx)
extern "C" FreeAim_t* FreeAim_t_Ctor_00592AE0(FreeAim_t* self)
{
    ClearFloats(self, 0x00, 12);  // three vectors, the first two are the directions
    ClearFloats(self, 0x64, 4);
    ClearFloats(self, 0x9C, 8);
    ClearFloats(self, 0xC8, 16);  // ends with the trail of the cursor
    return self;
}

// ---- Balance mini game --------------------------------------------------------------------------

// Fails the game when the cursor is no longer inside the circle.
// @fn 0x00596CA0 void(ecx)
extern "C" void QteGame_t_CheckFail_00596CA0(QteGame_t* self)
{
    float dx = self->targetX - self->cursorX;
    float dy = self->targetY - self->cursorY;
    float squared = (float)((double)dy * dy + (double)dx * dx);
    float distance = (float)sqrt(squared);
    float reach = distance + self->cursorRadius;
    if (self->radius < reach) {
        self->state = kQteFailed;
        self->stateTime = 0.0f;
    }
}

// Shows or hides the HUD items that would be in the way of the mini game.
// @fn 0x005974C0 void(s0)
extern "C" void QteGame_t_ShowHudElements_005974C0(int32_t visible)
{
    static const int32_t kItems[] = {0, 1, 2, 3, 6, 5, 4, 8};
    for (int32_t item : kItems) {
        HudManager_t_SetItemVisible_00559DA0(HudManager_t_GetInstance_0041CD6C(), item, visible);
    }
}

// @fn 0x00597550 eax(ecx)
extern "C" QteGame_t* QteGame_t_Ctor_00597550(QteGame_t* self)
{
    AT(float, self, 0x0) = 0.0f;
    AT(float, self, 0x4) = 0.0f;
    self->cursorX = 0.0f;
    self->cursorY = 0.0f;
    self->inputX = 0.0f;
    self->inputY = 0.0f;
    AT(float, self, 0x34) = 0.0f;
    AT(float, self, 0x38) = 0.0f;
    for (float& value : self->circlePoints) {
        value = 0.0f;
    }
    self->targetX = 0.0f;
    self->targetY = 0.0f;
    self->velocityX = 0.0f;
    self->velocityY = 0.0f;
    self->desiredVelocityX = 0.0f;
    self->desiredVelocityY = 0.0f;
    self->state = 0;
    return self;
}

// ---- Lure curve ---------------------------------------------------------------------------------

// Loads the textures once and prepares the ribbon: two white vertices for each step along the
// curve, with the texture running from 1 down to 1/18.
// @fn 0x005FC520 void(ecx)
extern "C" void LureTrajectory_t_Init_005FC520(LureTrajectory_t* self)
{
    if (g_LureCurveTexture_007970A0 == nullptr) {
        g_LureCurveTexture_007970A0 = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "LureHUDcurve");
    }
    if (g_LureTargetTexture_007970A4 == nullptr) {
        g_LureTargetTexture_007970A4 =
            TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "LureHUDtarget");
    }
    LureVertex* vertices = (LureVertex*)self->ribbonVertices;
    float v = 1.0f;
    for (int32_t i = 0; i < kNumLureSegments; i++) {
        LureVertex* left = &vertices[2 * i];
        LureVertex* right = &vertices[2 * i + 1];
        *left = {0.0f, v, 0xFFFFFFFF, 0.0f, 0.0f, 0.0f};
        *right = {1.0f, v, 0xFFFFFFFF, 0.0f, 0.0f, 0.0f};
        v = (float)((double)v - 0.055555556f);
    }
}

// @fn 0x005FC5F0 void(ecx)
extern "C" void LureTrajectory_t_Reinit_005FC5F0(LureTrajectory_t* self)
{
    LureTrajectory_t_Reset_005FC5D0(self);
    LureTrajectory_t_Init_005FC520(self);
}

// The velocity of a throw at 99% between the player's weakest and strongest, turned by a rotation.
// @fn 0x005FC720 void(s0,s1,s2)
extern "C" void LureTrajectory_GetThrowVelocity_005FC720(const CPlayerTypeData* typeData, const Quat* rotation, Vec4* out)
{
    const Vec4* weakest = &AT(const Vec4, typeData, 0x1500);    // minThrowVelocity
    const Vec4* strongest = &AT(const Vec4, typeData, 0x1510);  // maxThrowVelocity
    Vec4 range = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&range, strongest, weakest);
    Vec4 scaled = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&scaled, &range, 0.99f);
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, weakest, &scaled);
    Vec4 rotated = {0.0f, 0.0f, 0.0f, 0.0f};
    *out = *RotateVecByQuat_005FC610(&rotated, rotation, &velocity);
}

// ---- Start-up and exit --------------------------------------------------------------------------

// @fn 0x006342D0 void()
extern "C" void StaticInitMapNodes_006342D0()
{
    for (MapNode& node : g_MapNodes_0075D294) {
        for (float& value : node.values) {
            value = 0.0f;
        }
    }
    atexit(StaticDtorMapNodes_00636660);
}

// @fn 0x00634310 void()
extern "C" void StaticInitMapNoises_00634310()
{
    for (Vec2& position : g_NoisePositions_0075D0D0) {
        position.x = 0.0f;
        position.y = 0.0f;
    }
    atexit(StaticDtorMapNoises_00636670);
}

// @fn 0x00634420 void()
extern "C" void InitScaleInverse_75F0D0_00634420()
{
    g_HudScaleInverse_0075F0D0 = 1.0f / g_HudScale_0075F0CC;
}

// Frees the list of the script map icons.
// @fn 0x00636680 void()
extern "C" void StaticDtorRadarIcons_00636680()
{
    if (g_RadarIcons_0075D07C.first != nullptr) {
        Mem_Free_00580EF0(g_RadarIcons_0075D07C.first);
    }
    g_RadarIcons_0075D07C.first = nullptr;
    g_RadarIcons_0075D07C.last = nullptr;
    g_RadarIcons_0075D07C.end = nullptr;
}
