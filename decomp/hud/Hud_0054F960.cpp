// HUD: removing script map icons, drawing the radar map, the scale animations of the weapon swapper, health bar colours,
// the context button, the execution buttons, the inventory selector, free aim direction and the start of the sneak QTE.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCollectable.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/ExecutionTutorial_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/InventorySlot_t.h"
#include "mh2/classes/KeyFrameAnimPlayer_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/MapView_t.h"
#include "mh2/classes/QteGame_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WeaponSwapper.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"
#include "mh2/classes/neo_ContextButtonDisplay.h"
#include "mh2/classes/neo_ExecutionBox.h"
#include "mh2/classes/neo_ExecutionFrame.h"
#include "mh2/classes/neo_HudItem.h"
#include "mh2/classes/neo_InvStatus.h"
#include "mh2/classes/neo_InventorySelector.h"

enum {
    kNumMarkers = 10,
    kMaxBlips = 32,
    kSortInsertionMax = 32,  // std::sort: shorter ranges are sorted by insertion
    kNumExecutionBoxes = 15,
    kNumInventorySlots = 5,
    kNumCirclePoints = 50,

    kBlendSrcAlpha = 5,
    kBlendInvSrcAlpha = 6,

    kEntityFlagHidden = 0x800,      // (?) keeps the entity off the map
    kPlayerFreeLook = 0x40000,
    kWeaponTypeFists = 0x10,
    kContextIconAction = 13,        // (?)
    kActiveItemExecutionFrame = 12,

    // WeaponSwapper::state
    kSwapperIdle = 0,
    kSwapperWait = 3,

    // neo_InventorySelector::state
    kSelectorHidden = 0,
    kSelectorShown = 1,
    kSelectorSwap = 2,

    // neo_ExecutionBox::state
    kBoxMoving = 1,
    kBoxAtTarget = 2,
    kBoxFading = 3,
};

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

struct EntityNode {
    CEntity* entity;
    EntityNode* prev;
    EntityNode* next;
};

struct HealthBarColours {
    int32_t background[4];
    int32_t foreground[4];
    int32_t border[4];
};
MH2_SIZE(HealthBarColours, 0x30);

template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

extern "C" {
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void ExecutionBox_StopFade_00434C1D(neo_ExecutionBox* self);
void cAI_Goal_t_SetGuardFlag_0045EAE0(neo_ExecutionBox* self, word_t state);  // shared code: sets the state at +68
word_t AiRoutines_t_GetHomeNode_0045F000(neo_ExecutionBox* self);             // shared code: returns the state at +68
uint32_t Clock_t_GetElapsedMs_004B1840();
int32_t CCollectable_GetType_00526960(CCollectable* self);
void AdjustRectForAspect_0053F5F0(float* x, float* y, float* width, float* height, bool keepReference,
                                  bool centreVertically);
void WeaponSwap_SetShown_0054C0D0(uint8_t shown);
uint8_t WeaponSwap_IsShown_0054C0E0();
void Map_UpdateNoises_0054D070();
int32_t Map_IsMarked_0054D230(const CEntity* entity);
void RadarIcon_t_Dtor_0054D3C0(RadarIcon_t* self);
void Map_CollectExecutionAreas_0054D880(MapBlip* blips, int32_t* count);
void RadarIcon_DrawAll_0054E070(void* map);
void Map_DrawEntity_0054EBD0(CEntity* entity, int32_t visible);
void Map_BlipMakeHeap_0054F470(MapBlip* first, MapBlip* last);
void Map_BlipPartition_0054F680(MapBlipRange* middle, MapBlip* first, MapBlip* last);
void Map_BlipInsertionSort_0054F880(MapBlip* first, MapBlip* last);
void Map_BlipSortHeap_0054FA40(MapBlip* first, MapBlip* last);
const KeyFrame_t* KeyFrameAnimPlayer_t_Evaluate_00552240(KeyFrameAnimPlayer_t* self);
void WeaponSwapper_GetBankOffset_00555410(WeaponSwapper* self, float* offset);
void WeaponSwapper_AddLayoutPosition_00555430(WeaponSwapper* self, float* rect);
word_t WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(void* layout, word_t rectIndex);
word_t WeaponSwapperLayout_t_GetScaleInAnim_005562B0(WeaponSwapperLayout_t* self, word_t rectIndex);
word_t WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(WeaponSwapperLayout_t* self, word_t rectIndex);
void ExecutionBox_StartFade_00557660(neo_ExecutionBox* self);
word_t ExecutionBox_IsState1_00557790(neo_ExecutionBox* self);
void ExecutionFrame_UpdateGlitch_005581A0(neo_ExecutionFrame* self);
word_t HudManager_t_GetItem_00559EF0(HudManager_t* self, word_t item);
bool HudItem_ShouldDraw_0055AD50(neo_HudItem* self);
void* InventorySlot_t_Ctor_0055AF20(InventorySlot_t* self);
void InventorySlot_t_SetPosition_0055AF40(InventorySlot_t* self, float gridX, float gridY);
void InventorySlot_t_SetGlow_0055AF50(InventorySlot_t* self, word_t glow);
int32_t InventorySelector_UsesDefaultIconRect_0055B610(int32_t weaponType);
word_t InvStatus_GetSelectedSlotIcon_0055B7B0();
void InvStatus_GetSelectedSlotColour_0055B800(int32_t* red, int32_t* green, int32_t* blue, int32_t* alpha);
Texture_t* TextureManager_t_GetWeaponIcon_00569130(TextureManager_t* self, int32_t collectableType);
Texture_t* TextureManager_t_GetContextIcon_00569540(TextureManager_t* self, uint32_t icon);
Texture_t* TextureManager_t_FindTexture_00569630(TextureManager_t* self, const char* name);
void* ReturnThis_0056ABD0(void* self);
void Mem_Free_00580EF0(void* memory);
int32_t GetTableValue_6CDA00_00589B20(int32_t index);
ExecutionTutorial_t* ExecutionTutorial_t_GetInstance_00594D60();
void ExecutionTutorial_t_Process_00595040(ExecutionTutorial_t* self);
int32_t CPlayer_GetExecutionLevel_00599840(CPlayer* self);
void* String_t_String_t_005FDA60(void* self);
word_t SetBlendFunc_00609480(word_t source, word_t dest);
void PushBlendState_006094C0();
word_t PopBlendState_006094F0();
void Vec3_Negate_0060D8C0(uint8_t* out, uint8_t* v);
int32_t _memmove_s_006185D6(void* dest, uint32_t destSize, const void* source, uint32_t count);
void _invalid_parameter_noinfo_00618954();

extern uint8_t vt_neo_HudItem_00664854[];
extern uint8_t vt_neo_InventorySelector_00664EFC[];

extern HealthBarColours g_HealthBarColours_006A5DF8[3];  // normal, alert, hiding
extern float g_ExecutionBoxMoveSpeed_006A5FC4;           // part of the start position per frame
extern float g_ExecutionBoxTargetOffsetX_006A5FC8;       // from the execution frame
extern float g_ExecutionBoxTargetWidth_006A5FCC;
extern float g_QteCursorRadius_006CFC54;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern EntityNode* g_EntityListHead_00757628;
extern EntityNode* g_EntityListIter_00757630;
extern float g_CrosshairX_0075B11C;  // 0 to 1
extern float g_CrosshairY_0075B120;
extern TextureManager_t g_TextureManager_0075BDB8;

// Textures of the execution buttons, inside the texture manager.
extern void* g_ButtonDefault_0075C084;
extern void* g_Button4_0075C0A4;
extern void* g_Button3_0075C0A8;
extern void* g_Button1_0075C0AC;
extern void* g_Button2_0075C0B0;
extern void* g_Button5A_0075C0B4;
extern void* g_Button5B_0075C0B8;
extern void* g_Button6A_0075C0BC;
extern void* g_Button6B_0075C0C0;
extern void* g_Button9A_0075C0C4;
extern void* g_Button9B_0075C0C8;
extern void* g_Button7A_0075C0CC;
extern void* g_Button7B_0075C0D0;
extern void* g_Button7C_0075C0D4;
extern void* g_Button7D_0075C0D8;
extern void* g_Button7E_0075C0DC;
extern void* g_Button8A_0075C0E0;
extern void* g_Button8B_0075C0E4;

extern int32_t g_SelectedSlot_0075CF38;
extern Texture_t* g_SlotIcons_0075CF5C[kNumInventorySlots];
extern CEntity* g_MarkerEntities_0075CFA8[kNumMarkers];
extern MapView_t g_MapFixed_0075CFF8;
extern StdVector<RadarIcon_t*> g_RadarIcons_0075D07C;
extern float g_IconScale_0075F0C8;  // texture pixels to screen
extern bool g_Unknown_0076E5B3;     // like g_Paused, stops the game clock; here the selector is open
extern CPlayer* g_Player_00789490;
}
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x0041CD6C eax()
// @abi 0x00434C1D void(ecx)
// @abi 0x0045EAE0 void(ecx,s0)
// @abi 0x0045F000 eax(ecx)
// @abi 0x004B1840 eax()
// @abi 0x00526960 eax(ecx)
// @abi 0x0053F5F0 void(s0,s1,s2,s3,s4:b,s5:b)
// @abi 0x0054C0D0 void(s0:b)
// @abi 0x0054C0E0 al()
// @abi 0x0054D070 void()
// @abi 0x0054D230 eax(s0)
// @abi 0x0054D3C0 void(ecx)
// @abi 0x0054D880 void(s0,s1)
// @abi 0x0054E070 void(s0)
// @abi 0x0054EBD0 void(s0,s1)
// @abi 0x0054F470 void(s0,s1)
// @abi 0x0054F680 void(s0,s1,s2)
// @abi 0x0054F880 void(s0,s1)
// @abi 0x0054FA40 void(s0,s1)
// @abi 0x00552240 eax(ecx)
// @abi 0x00555410 void(ecx,s0)
// @abi 0x00555430 void(ecx,s0)
// @abi 0x00556210 eax(ecx,s0)
// @abi 0x005562B0 eax(ecx,s0)
// @abi 0x005562D0 eax(ecx,s0)
// @abi 0x00557660 void(ecx)
// @abi 0x00557790 eax(ecx)
// @abi 0x005581A0 void(ecx)
// @abi 0x00559EF0 eax(ecx,s0)
// @abi 0x0055AD50 al(ecx)
// @abi 0x0055AF20 eax(ecx)
// @abi 0x0055AF40 void(ecx,s0,s1)
// @abi 0x0055AF50 void(ecx,s0)
// @abi 0x0055B610 eax(s0)
// @abi 0x0055B7B0 eax()
// @abi 0x0055B800 void(s0,s1,s2,s3)
// @abi 0x00569130 eax(ecx,s0)
// @abi 0x00569540 eax(ecx,s0)
// @abi 0x00569630 eax(ecx,s0)
// @abi 0x0056ABD0 eax(ecx)
// @abi 0x00580EF0 void(s0)
// @abi 0x00589B20 eax(s0)
// @abi 0x00594D60 eax()
// @abi 0x00595040 void(ecx)
// @abi 0x00599840 eax(ecx)
// @abi 0x005FDA60 eax(ecx)
// @abi 0x00609480 eax(s0,s1)
// @abi 0x006094C0 void()
// @abi 0x006094F0 eax()
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x006185D6 eax(s0,s1,s2,s3)
// @abi 0x00618954 void()

// ---- Script map icons ---------------------------------------------------------------------------

static void DeleteRadarIcon(RadarIcon_t* icon)
{
    RadarIcon_t_Dtor_0054D3C0(icon);
    Mem_Free_00580EF0(icon);
}

// Deletes the first script map icon with this name.
// The original walks the vector with the library's checked iterators.
// @fn 0x0054F960 void(s0)
extern "C" void RadarIcon_Remove_0054F960(const char* name)
{
    StdVector<RadarIcon_t*>& icons = g_RadarIcons_0075D07C;
    RadarIcon_t** entry = icons.first;
    if (entry > icons.last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;; entry++) {
        RadarIcon_t** end = icons.last;
        if (icons.first > end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry >= end) {
            return;
        }
        if (entry >= icons.last) {
            _invalid_parameter_noinfo_00618954();
        }
        RadarIcon_t* icon = *entry;
        if (strcmp(icon->name, name) == 0) {
            int32_t numAfter = (int32_t)(icons.last - (entry + 1));
            if (numAfter > 0) {
                uint32_t size = (uint32_t)numAfter * sizeof(RadarIcon_t*);
                _memmove_s_006185D6(entry, size, entry + 1, size);
            }
            icons.last--;
            DeleteRadarIcon(icon);
            return;
        }
        if (entry >= icons.last) {
            _invalid_parameter_noinfo_00618954();
        }
    }
}

// Deletes all script map icons and the storage of the vector.
// @fn 0x0040DC53 void()
extern "C" void RadarIcon_RemoveAll_0040DC53()
{
    StdVector<RadarIcon_t*>& icons = g_RadarIcons_0075D07C;
    for (uint32_t i = 0; icons.first != nullptr && i < (uint32_t)(icons.last - icons.first); i++) {
        if (icons.first[i] != nullptr) {
            DeleteRadarIcon(icons.first[i]);
        }
    }

    // erase(begin(), end()) with checked iterators
    RadarIcon_t** eraseEnd = icons.last;
    if (icons.first > icons.last) {
        _invalid_parameter_noinfo_00618954();
    }
    RadarIcon_t** eraseBegin = icons.first;
    if (icons.first > icons.last) {
        _invalid_parameter_noinfo_00618954();
    }
    if (eraseBegin != eraseEnd) {
        int32_t numAfter = (int32_t)(icons.last - eraseEnd);  // always 0
        if (numAfter > 0) {
            uint32_t size = (uint32_t)numAfter * sizeof(RadarIcon_t*);
            _memmove_s_006185D6(eraseBegin, size, eraseEnd, size);
        }
    }

    RadarIcon_t** storage = icons.first;
    icons.first = nullptr;
    icons.last = nullptr;
    icons.end = nullptr;
    if (storage != nullptr) {
        Mem_Free_00580EF0(storage);
    }
}

// ---- Radar map ----------------------------------------------------------------------------------

// std::sort: quicksort that changes to heap sort when `depthLimit` runs out.
// @fn 0x0054FA90 void(s0,s1,s2)
extern "C" void Map_BlipSort_0054FA90(MapBlip* first, MapBlip* last, int32_t depthLimit)
{
    int32_t count = (int32_t)(last - first);
    while (count > kSortInsertionMax) {
        if (depthLimit <= 0) {
            Map_BlipMakeHeap_0054F470(first, last);
            Map_BlipSortHeap_0054FA40(first, last);
            return;
        }
        MapBlipRange middle;
        Map_BlipPartition_0054F680(&middle, first, last);
        depthLimit /= 2;
        depthLimit += depthLimit / 2;
        // Recurse into the smaller part, go on with the larger one.
        if (middle.first - first < last - middle.last) {
            Map_BlipSort_0054FA90(first, middle.first, depthLimit);
            first = middle.last;
        } else {
            Map_BlipSort_0054FA90(middle.last, last, depthLimit);
            last = middle.first;
        }
        count = (int32_t)(last - first);
    }
    if (count > 1) {
        Map_BlipInsertionSort_0054F880(first, last);
    }
}

static bool HasClass(uint32_t classFlags, uint32_t entityClass)
{
    return (classFlags & entityClass) == entityClass;
}

// True for the kinds of entity that show on the map without being marked.
static bool ShowsOnMap(const CEntity* entity)
{
    uint32_t classFlags = entity->classFlags;
    bool hidden = (entity->flags & kEntityFlagHidden) != 0;
    if (HasClass(classFlags, 0x1F) && !hidden) {
        return true;
    }
    if (entity->noiseRadius != 0
        && (HasClass(classFlags, 0x8001) || HasClass(classFlags, 0x60001) || HasClass(classFlags, 0x200001))) {
        return true;
    }
    return classFlags == 0x181 && !hidden;
}

// Draws the entities, the noises and the script icons of the radar map.
// @fn 0x0054FB60 void()
extern "C" void Map_Draw_0054FB60()
{
    MapBlip blips[kMaxBlips];
    blips[0].entity = (CEntity*)g_Player_00789490;
    blips[0].visible = 1;
    int32_t count = 1;
    Map_CollectExecutionAreas_0054D880(blips, &count);

    EntityNode* node = g_EntityListHead_00757628;
    g_EntityListIter_00757630 = node;
    while (node != nullptr && node->entity != nullptr) {
        CEntity* entity = node->entity;
        bool shown = ShowsOnMap(entity);
        if (Map_IsMarked_0054D230(entity) == 0 && shown && count < kMaxBlips) {
            blips[count].entity = entity;
            blips[count].visible = 1;
            count++;
        }
        node = node->next;
        g_EntityListIter_00757630 = node;
    }

    for (int32_t i = 0; i < kNumMarkers; i++) {
        CEntity* entity = g_MarkerEntities_0075CFA8[i];
        if (entity != nullptr && count < kMaxBlips) {
            blips[count].entity = entity;
            blips[count].visible = HasClass(entity->classFlags, 7);
            count++;
        }
    }

    Map_UpdateNoises_0054D070();
    Map_BlipSort_0054FA90(blips, blips + count, count);
    for (int32_t i = 0; i < count; i++) {
        Map_DrawEntity_0054EBD0(blips[i].entity, blips[i].visible);
    }
    RadarIcon_DrawAll_0054E070(&g_MapFixed_0075CFF8);
}

// ---- Weapon swapper -----------------------------------------------------------------------------

// Draws the current weapon with the scale in or scale out animation.
// Returns true when the animation has ended.
static bool DrawScaledWeapon(WeaponSwapper* self, void* texture, uint32_t colour, int32_t rectIndex, bool scaleIn)
{
    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlendSrcAlpha, kBlendInvSrcAlpha);

    float position[2] = {0.0f, 0.0f};
    WeaponSwapper_GetBankOffset_00555410(self, position);
    WeaponSwapper_AddLayoutPosition_00555430(self, position);

    // The animation player starts at the `anim` member.
    KeyFrameAnimPlayer_t* player = (KeyFrameAnimPlayer_t*)&self->anim;
    word_t anim = scaleIn ? WeaponSwapperLayout_t_GetScaleInAnim_005562B0(self->layout, (word_t)rectIndex)
                          : WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(self->layout, (word_t)rectIndex);
    self->anim = (KeyFrameAnim_t*)anim;
    const KeyFrame_t* key = KeyFrameAnimPlayer_t_Evaluate_00552240(player);
    float offsetX = key->offsetX;
    float offsetY = key->offsetY;
    key = KeyFrameAnimPlayer_t_Evaluate_00552240(player);
    float scaleX = key->scaleX;
    float scaleY = key->scaleY;

    const Vec4 rect =
        *(const Vec4*)WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(self->layout, (word_t)rectIndex);
    float x = offsetX + position[0];
    float y = offsetY + position[1];
    float width = scaleX * rect.z;
    float height = scaleY * rect.w;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, true, rectIndex == 0);
    CIm_t_DrawSprite_0042041B(x, y, width, height, colour & 0xFF, colour >> 8 & 0xFF, colour >> 16 & 0xFF, colour >> 24,
                              texture, false, 0, 0);
    PopBlendState_006094F0();

    return self->anim != nullptr && self->animTime > self->anim->duration;
}

// State 1: the current weapon comes in.
// @fn 0x00555850 void(ecx,s0,s1,s2,s3)
extern "C" void WeaponSwapper_DrawScaleIn_00555850(WeaponSwapper* self, void* texture, void* nextTexture,
                                                   uint32_t colour, int32_t rectIndex)
{
    if (DrawScaledWeapon(self, texture, colour, rectIndex, true)) {
        self->state = kSwapperWait;
        self->animating = false;
        self->resetTime = true;
    }
}

// State 2: the current weapon goes out.
// @fn 0x005559D0 void(ecx,s0,s1,s2,s3)
extern "C" void WeaponSwapper_DrawScaleOut_005559D0(WeaponSwapper* self, void* texture, void* nextTexture,
                                                    uint32_t colour, int32_t rectIndex)
{
    if (DrawScaledWeapon(self, texture, colour, rectIndex, false)) {
        self->state = kSwapperIdle;
        self->animating = false;
        self->resetTime = true;
        if (self->leftBank == 0) {
            WeaponSwap_SetShown_0054C0D0(0);
        }
    }
}

// Frees the keys of two animations, last one first.
static void FreeAnimKeys(uint8_t* anims)
{
    for (int32_t i = 1; i >= 0; i--) {
        KeyFrameAnim_t* anim = (KeyFrameAnim_t*)anims + i;
        if (anim->begin != nullptr) {
            Mem_Free_00580EF0(anim->begin);
        }
        anim->begin = nullptr;
        anim->end = nullptr;
        anim->capacity = nullptr;
    }
}

// @fn 0x0055A480 void(ecx)
extern "C" void WeaponSwapperLayout_t_Dtor_0055A480(WeaponSwapperLayout_t* self)
{
    FreeAnimKeys(self->scaleOutAnims);
    FreeAnimKeys(self->scaleInAnims);
    FreeAnimKeys(self->nextSwivelAnims);
    FreeAnimKeys(self->currentSwivelAnims);
}

// ---- Health bar and context button --------------------------------------------------------------

// Sets one of the health bar colours; the name says which, like HEALTHBAR_ALERT_BORDER.
// Returns false for an unknown name.
// @fn 0x005566B0 al(s0,s1,s2,s3,s4)
extern "C" bool SetHealthBarColour_005566B0(const char* name, int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    int32_t mode;
    if (strstr(name, "NORMAL") != nullptr) {
        mode = 0;
    } else if (strstr(name, "ALERT") != nullptr) {
        mode = 1;
    } else if (strstr(name, "HIDING") != nullptr) {
        mode = 2;
    } else {
        return false;
    }

    int32_t* colour;
    if (strstr(name, "BACKGROUND") != nullptr) {
        colour = g_HealthBarColours_006A5DF8[mode].background;
    } else if (strstr(name, "FOREGROUND") != nullptr) {
        colour = g_HealthBarColours_006A5DF8[mode].foreground;
    } else if (strstr(name, "BORDER") != nullptr) {
        colour = g_HealthBarColours_006A5DF8[mode].border;
    } else {
        return false;
    }
    colour[0] = red;
    colour[1] = green;
    colour[2] = blue;
    colour[3] = alpha;
    return true;
}

// Shows the action button when the player can do something here.
// @fn 0x00556D10 void(ecx)
extern "C" void ContextButtonDisplay_Draw_00556D10(neo_ContextButtonDisplay* self)
{
    if (!HudItem_ShouldDraw_0055AD50(self) || (g_Player_00789490->playerFlags & kPlayerFreeLook) != 0) {
        return;
    }
    bool showIcon = false;
    switch (g_Player_00789490->selectedWeaponSlot) {  // what the action button would do
    case 1:
    case 2:
    case 3:
    case 5:
    case 6:
    case 8:
    case 10:
    case 11:
    case 13:
        showIcon = true;
        break;
    case 0:
    case 7:
    case 12:
        break;
    default:
        return;
    }

    float x = 0.0f;
    float y = 0.0f;
    float width = 0.05f;
    float height = 0.05f;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, false, false);
    x = (float)((double)self->width + self->x - width);
    y = (float)(self->y - 0.009999999776482582);
    if (showIcon) {
        Texture_t* icon = TextureManager_t_GetContextIcon_00569540(&g_TextureManager_0075BDB8, kContextIconAction);
        CIm_t_DrawSprite_0042041B(x, y, width, height, 200, 200, 200, 255, icon, false, 0, 0);
    }
}

// ---- Execution buttons --------------------------------------------------------------------------

// Sets the colour of the button for the execution level, and the darker inner colour for its state.
// @fn 0x00557480 void(ecx)
extern "C" void ExecutionBox_UpdateColour_00557480(neo_ExecutionBox* self)
{
    int32_t level = 0;
    if (!ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved && g_Player_00789490 != nullptr) {
        level = CPlayer_GetExecutionLevel_00599840(g_Player_00789490);
    }

    // How much darker the inner colour is in states 0 and 6, and in states 3 and 7.
    int32_t dimRed, dimGreen, dimBlue;
    int32_t darkRed, darkGreen, darkBlue;
    if (level == 0) {
        self->red = 255;
        self->green = 255;
        self->blue = 255;
        dimRed = dimGreen = dimBlue = 150;
        darkRed = darkGreen = darkBlue = 212;
    } else if (level == 1) {
        self->red = 219;
        self->green = 175;
        self->blue = 3;
        dimRed = 76;
        dimGreen = 61;
        dimBlue = 2;
        darkRed = 176;
        darkGreen = 130;
        darkBlue = -40;
    } else {
        self->red = 170;
        self->green = 43;
        self->blue = 43;
        dimRed = 41;
        dimGreen = 26;
        dimBlue = 26;
        darkRed = 127;
        darkGreen = 0;
        darkBlue = 0;
    }

    switch (self->state) {
    case 0:
    case 6:
        self->innerRed = self->red - dimRed;
        self->innerGreen = self->green - dimGreen;
        self->innerBlue = self->blue - dimBlue;
        break;
    case 3:
    case 7:
        self->innerRed = self->red - darkRed;
        self->innerGreen = self->green - darkGreen;
        self->innerBlue = self->blue - darkBlue;
        break;
    default:
        self->innerRed = self->red;
        self->innerGreen = self->green;
        self->innerBlue = self->blue;
        break;
    }
}

// Picks the textures for a button or stick movement; more than one texture makes an animation.
// @fn 0x005577A0 void(ecx,s0)
extern "C" void ExecutionBox_SetButton_005577A0(neo_ExecutionBox* self, int32_t button)
{
    // The button number goes into the last texture pointer (+64), which only button 7 uses.
    self->frameTextures[4] = (void*)(word_t)button;
    switch (button) {
    case 1:
        self->frameTextures[0] = g_Button1_0075C0AC;
        self->frameCount = 1;
        break;
    case 2:
        self->frameTextures[0] = g_Button2_0075C0B0;
        self->frameCount = 1;
        break;
    case 3:
        self->frameTextures[0] = g_Button3_0075C0A8;
        self->frameCount = 1;
        break;
    case 4:
        self->frameTextures[0] = g_Button4_0075C0A4;
        self->frameCount = 1;
        break;
    case 5:
        self->frameTextures[0] = g_Button5A_0075C0B4;
        self->frameTextures[1] = g_Button5B_0075C0B8;
        self->frameCount = 2;
        break;
    case 6:
        self->frameTextures[0] = g_Button6A_0075C0BC;
        self->frameTextures[1] = g_Button6B_0075C0C0;
        self->frameCount = 2;
        break;
    case 7:
        self->frameTextures[0] = g_Button7A_0075C0CC;
        self->frameTextures[1] = g_Button7B_0075C0D0;
        self->frameTextures[2] = g_Button7C_0075C0D4;
        self->frameTextures[3] = g_Button7D_0075C0D8;
        self->frameTextures[4] = g_Button7E_0075C0DC;
        self->frameCount = 5;
        break;
    case 8:
        self->frameTextures[0] = g_Button8A_0075C0E0;
        self->frameTextures[1] = g_Button8B_0075C0E4;
        self->frameCount = 2;
        break;
    case 9:
        self->frameTextures[0] = g_Button9A_0075C0C4;
        self->frameTextures[1] = g_Button9B_0075C0C8;
        self->frameCount = 2;
        break;
    default:
        self->frameTextures[0] = g_ButtonDefault_0075C084;
        self->frameCount = 1;
        break;
    }
}

// In state 1 moves the button towards its place in the execution frame while its size changes; then state 2.
// @fn 0x00557950 void(ecx)
extern "C" void ExecutionBox_UpdateMoveToTarget_00557950(neo_ExecutionBox* self)
{
    self->alpha = 255;
    if (self->state != kBoxMoving) {
        if (self->state == kBoxFading) {
            ExecutionBox_StopFade_00434C1D(self);
            // The original stores the result of StopFade, which returns nothing: eax still holds the state.
            self->animState = kBoxFading;
        }
        self->fading = false;
        return;
    }

    AT(float, self, 0xA8) = 0.0f;  // offset in y
    self->alpha = 255;
    HudManager_t* hud = HudManager_t_GetInstance_0041CD6C();
    const neo_HudItem* frame = (const neo_HudItem*)HudManager_t_GetItem_00559EF0(hud, kActiveItemExecutionFrame);
    float frameX = frame->x;
    float targetWidth = g_ExecutionBoxTargetWidth_006A5FCC;
    float targetHeight = (float)((double)self->height / self->width * targetWidth);
    double targetX = (double)g_ExecutionBoxTargetOffsetX_006A5FC8 + frameX;

    // 1 at the start, 0 at the target
    float distance = (float)(self->x - targetX);
    float remaining = (float)(((double)self->offsetX + self->x - targetX) / distance);
    if (remaining <= 0.0f) {
        self->animState = kBoxAtTarget;
        self->state = kBoxAtTarget;
        self->fading = false;
        self->offsetX = (float)(targetX - self->x);
        self->currentWidth = targetWidth;
        self->currentHeight = targetHeight;
        return;
    }
    self->offsetX = (float)(self->offsetX - (double)self->x * g_ExecutionBoxMoveSpeed_006A5FC4);
    double done = 1.0 - remaining;
    self->currentWidth = (float)(((double)targetWidth - self->width) * done + self->width);
    self->currentHeight = (float)(((double)targetHeight - self->height) * done + self->height);
}

// Draws the row of buttons of the execution. Each button first goes on to its next state.
// @fn 0x00558500 void(ecx)
extern "C" void ExecutionFrame_Render_00558500(neo_ExecutionFrame* self)
{
    if (!HudItem_ShouldDraw_0055AD50(self)) {
        return;
    }
    for (int32_t i = 0; i < kNumExecutionBoxes; i++) {
        ExecutionBox_IsState1_00557790((neo_ExecutionBox*)self->boxes[i]);  // result not used
    }
    if (ExecutionTutorial_t_GetInstance_00594D60()->textStateSaved) {
        ExecutionTutorial_t_Process_00595040(ExecutionTutorial_t_GetInstance_00594D60());
    }

    ExecutionFrame_UpdateGlitch_005581A0(self);
    for (int32_t i = 0; i < kNumExecutionBoxes; i++) {
        neo_ExecutionBox* box = (neo_ExecutionBox*)self->boxes[i];
        ExecutionBox_UpdateColour_00557480(box);
        switch (AiRoutines_t_GetHomeNode_0045F000(box)) {
        case 0:
            cAI_Goal_t_SetGuardFlag_0045EAE0(box, 0);
            break;
        case 1:
            cAI_Goal_t_SetGuardFlag_0045EAE0(box, 1);
            ExecutionBox_StartFade_00557660(box);
            break;
        case 2:
            cAI_Goal_t_SetGuardFlag_0045EAE0(box, 2);
            ExecutionBox_StartFade_00557660(box);
            break;
        case 3:
            cAI_Goal_t_SetGuardFlag_0045EAE0(box, 5);
            ExecutionBox_StartFade_00557660(box);
            break;
        case 5:
            cAI_Goal_t_SetGuardFlag_0045EAE0(box, 3);
            ExecutionBox_StartFade_00557660(box);
            break;
        default:
            break;
        }
        if (box->visible) {
            CallThis<void>(VFUNC(box, 0x4), box);  // Render
        }
    }
}

// ---- Inventory ----------------------------------------------------------------------------------

static InventorySlot_t* SelectorSlots(neo_InventorySelector* self)
{
    return &AT(InventorySlot_t, self, 0x54);
}

// Slot 0 is in the middle of a cross, the others are around it.
// @fn 0x0055AFF0 eax(ecx)
extern "C" neo_InventorySelector* InventorySelector_Ctor_0055AFF0(neo_InventorySelector* self)
{
    self->vtable = (void**)vt_neo_HudItem_00664854;
    String_t_String_t_005FDA60(&self->text);
    self->vtable = (void**)vt_neo_InventorySelector_00664EFC;

    InventorySlot_t* slots = SelectorSlots(self);
    for (int32_t i = 0; i < kNumInventorySlots; i++) {
        InventorySlot_t_Ctor_0055AF20(&slots[i]);
    }
    InventorySlot_t_SetPosition_0055AF40(&slots[0], 1.0f, 1.0f);
    InventorySlot_t_SetPosition_0055AF40(&slots[1], 1.0f, 0.0f);
    InventorySlot_t_SetPosition_0055AF40(&slots[2], 2.0f, 1.0f);
    InventorySlot_t_SetPosition_0055AF40(&slots[3], 0.0f, 1.0f);
    InventorySlot_t_SetPosition_0055AF40(&slots[4], 1.0f, 2.0f);

    self->pulseCounter = 0;
    self->bracketTexture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "FE_inv_bracket");
    self->frameTexture = TextureManager_t_FindTexture_00569630(&g_TextureManager_0075BDB8, "FE_inv_frame");
    self->state = kSelectorHidden;
    self->timer = 0;
    self->selectedSlot = -1;
    return self;
}

// Gives the slot a new icon and works out its size on the screen.
static void SetSlotIcon(InventorySlot_t* slot, Texture_t* icon)
{
    if (slot->icon == icon) {
        return;
    }
    slot->icon = icon;
    if (icon != nullptr) {
        double scale = g_IconScale_0075F0C8;
        slot->iconWidth = (float)((double)(uint32_t)icon->width * scale / 1.7777777910232544);  // 16:9
        slot->iconHeight = (float)((double)(uint32_t)icon->height * scale);
    }
}

// Runs the timer that closes the selector, and updates the icons and the glow of the selected slot.
// @fn 0x0055B0F0 void(ecx)
extern "C" void InventorySelector_UpdateSlots_0055B0F0(neo_InventorySelector* self)
{
    if (!g_Unknown_0076E5B3) {
        self->state = kSelectorHidden;
        self->selectedSlot = g_SelectedSlot_0075CF38;
    } else if (self->selectedSlot != g_SelectedSlot_0075CF38) {
        self->state = kSelectorSwap;
        self->selectedSlot = g_SelectedSlot_0075CF38;
        self->timer = 750;
    } else if (self->state == kSelectorHidden) {
        self->state = kSelectorShown;
        self->timer = 3000;
    }

    if (self->timer > 0) {
        uint32_t elapsed = g_FrameDeltaMs_006ECE5C;
        if (elapsed == 0) {
            elapsed = 1;
        }
        self->timer = (int32_t)((uint32_t)self->timer - elapsed);
        if (self->timer <= 0) {
            g_Unknown_0076E5B3 = false;
        }
    }

    // The glow goes up and down in 16 frames; after a change of slot it blinks.
    self->pulseCounter++;
    int32_t pulse = self->pulseCounter & 15;
    if (pulse > 8) {
        pulse = 16 - pulse;
    }
    int32_t glow = pulse * 8 + 20;
    if (self->state == kSelectorSwap) {
        glow = (self->timer & 0x80) != 0 ? 120 : 0;
    }

    InventorySlot_t* slots = SelectorSlots(self);
    bool slotSelected = false;
    for (int32_t i = 1; i < kNumInventorySlots; i++) {
        CCollectable* item = (CCollectable*)((CInventory*)g_Player_00789490->inventory)->slots[i];
        Texture_t* icon = g_SlotIcons_0075CF5C[i];
        if (item == nullptr || CCollectable_GetType_00526960(item) == kWeaponTypeFists) {
            icon = nullptr;
        }
        SetSlotIcon(&slots[i], icon);
        if (i == g_SelectedSlot_0075CF38) {
            InventorySlot_t_SetGlow_0055AF50(&slots[i], (word_t)glow);
            slotSelected = true;
        } else {
            InventorySlot_t_SetGlow_0055AF50(&slots[i], 0);
        }
    }

    // The middle slot is the fists, selected when no other slot is.
    SetSlotIcon(&slots[0], TextureManager_t_GetWeaponIcon_00569130(&g_TextureManager_0075BDB8, kWeaponTypeFists));
    InventorySlot_t_SetGlow_0055AF50(&slots[0], slotSelected ? 0 : (word_t)glow);
}

// Draws the icon of the selected weapon, unless the weapon swapper shows it.
// @fn 0x0055B890 void(ecx)
extern "C" void InvStatus_DrawWeaponIcon_0055B890(neo_InvStatus* self)
{
    if (WeaponSwap_IsShown_0054C0E0()) {
        return;
    }
    Texture_t* icon = (Texture_t*)InvStatus_GetSelectedSlotIcon_0055B7B0();
    if (icon == nullptr) {
        self->icon = nullptr;
        return;
    }

    PushBlendState_006094C0();
    SetBlendFunc_00609480(kBlendSrcAlpha, kBlendInvSrcAlpha);
    int32_t red, green, blue, alpha;
    InvStatus_GetSelectedSlotColour_0055B800(&red, &green, &blue, &alpha);

    CCollectable* weapon =
        (CCollectable*)((CInventory*)g_Player_00789490->inventory)->slots[g_SelectedSlot_0075CF38];
    int32_t rectIndex = InventorySelector_UsesDefaultIconRect_0055B610(CCollectable_GetType_00526960(weapon));
    // The layout starts with its position; the rectangles follow, as in WeaponSwapperLayout_t.
    void* layout = AT(void*, self, 0xE4);
    const Vec4 rect = *(const Vec4*)WeaponSwapperLayout_t_GetCurrentWeaponRect_00556210(layout, (word_t)rectIndex);
    const Vec4 position = *(const Vec4*)ReturnThis_0056ABD0(AT(void*, self, 0xE4));
    float x = position.x + rect.x;
    float y = position.y + rect.y;
    float width = rect.z;
    float height = rect.w;
    AdjustRectForAspect_0053F5F0(&x, &y, &width, &height, true, rectIndex == 0);
    CIm_t_DrawSprite_0042041B(x, y, width, height, red, green, blue, alpha, icon, false, 0, 0);
    PopBlendState_006094F0();
    self->icon = icon;
}

// ---- Free aim and the sneak QTE -----------------------------------------------------------------

// Works out the direction through the crosshair from the camera matrix and the projection matrix.
// @fn 0x00592BB0 void(ecx,s0,s1)
extern "C" void FreeAim_t_UpdateDirectionFromCursor_00592BB0(FreeAim_t* self, const float* camera,
                                                             const float* projection)
{
    float viewX = (float)-(((double)g_CrosshairX_0075B11C * 2.0 - 1.0) / projection[0]);
    float viewY = (float)(((double)g_CrosshairY_0075B120 * 2.0 - 1.0) / projection[5]);
    Vec4 toCamera;
    toCamera.w = 0.0f;
    toCamera.x = (float)((double)camera[4] * viewY + (double)camera[0] * viewX + camera[8]);
    toCamera.y = (float)((double)camera[5] * viewY + (double)camera[1] * viewX + camera[9]);
    toCamera.z = (float)((double)camera[6] * viewY + (double)camera[2] * viewX + camera[10]);

    // Both directions are four floats.
    AT(Vec4, self, 0x10) = AT(Vec4, self, 0x0);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0((uint8_t*)&direction, (uint8_t*)&toCamera);
    AT(Vec4, self, 0x0) = direction;
}

// Resets the game and builds the unit circle used to draw it.
// @fn 0x005973B0 void(ecx)
extern "C" void QteGame_t_Start_005973B0(QteGame_t* self)
{
    AT(float, self, 0x4) = 0.0f;
    AT(float, self, 0x0) = 0.0f;
    self->state = 1;
    self->cursorRadius = g_QteCursorRadius_006CFC54;
    self->cursorY = 0.0f;
    self->cursorX = 0.0f;
    self->lastTime = (float)((double)Clock_t_GetElapsedMs_004B1840() / 1000.0);

    // Colour bytes at +3D (?): the table value is stored unaligned, then its last byte becomes 100.
    int32_t colour = GetTableValue_6CDA00_00589B20(15);
    self->stateTime = 0.0f;
    AT(int32_t, self, 0x3D) = colour;
    self->wanderTimer = 0.0f;
    AT(uint8_t, self, 0x40) = 100;
    self->desiredVelocityX = 0.0f;
    self->desiredVelocityY = 0.0f;
    self->velocityX = 0.0f;
    self->velocityY = 0.0f;
    self->insideTime = 0.0f;
    AT(uint8_t, self, 0x41) = 0;
    AT(float, self, 0x34) = 0.5f;
    AT(float, self, 0x38) = 0.9f;
    self->inputX = 0.0f;
    self->inputY = 0.0f;

    for (uint32_t i = 0; i < kNumCirclePoints; i++) {
        float angle = (float)((double)i * 6.2831854820251465 / 50.0);
        self->circlePoints[2 * i] = (float)cos(angle);
        self->circlePoints[2 * i + 1] = (float)sin(angle);
    }
    AT(float, self, 0x30) = 1.0f;
    AT(uint8_t, self, 0x3C) = 0;
    self->started = false;
}
