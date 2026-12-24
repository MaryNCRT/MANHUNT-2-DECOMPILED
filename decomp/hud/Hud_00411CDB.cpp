// Camera shake start, and HUD state: crosshair, countdown timer, goals list, inventory slot selection and the radar map
// (colours, entity markers, noise rings, script icons, blip sorting).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CInventory.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/TextureManager_t.h"

typedef uint16_t wchar16;

enum {
    kNumGoals = 6,
    kNumWeaponSlots = 5,
    kNumCategoryColours = 7,
    kNumMapColours = 30,
    kNumMarkers = 10,
    kNumNoises = 16,
    kMaxExecutionBlips = 32,

    kFrontendInGame = 2,
    kWeaponTypeFists = 0x10,
    kEventCountdownExpired = 0x4D,

    kClassPlayer = 0x20F,
    kClassTrigger = 0x400001,
    kClassExecutionArea = (int32_t)0x80000001,
};

// Colour of one collectable category, set from the settings file.
struct CategoryColour {
    int32_t id;  // (?)
    const char* name;
    float r, g, b, a;
};
MH2_SIZE(CategoryColour, 0x18);

struct MapColour {
    int32_t id;
    const char* name;  // MAP_COLOR_*
    int32_t r, g, b;
};
MH2_SIZE(MapColour, 0x14);

// One entity to draw on the map.
struct MapBlip {
    CEntity* entity;
    uint8_t visible;  // (?) set to 1 for execution areas
    uint8_t unk_5[3];
};
MH2_SIZE(MapBlip, 8);

struct EntityNode {
    CEntity* entity;
    EntityNode* prev;
    EntityNode* next;
};

extern "C" {
int32_t GetFrontendMode_004103A7();
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
word_t ReturnZero_004E08D0();
wchar16* Collectable_GetHudTexture_005248D0(int32_t collectableType);
int32_t CCollectable_GetSlotClass_00526970(CCollectable* self);
bool EnvironmentalExecution_IsMarkerVisible_00536810(EnvironmentalExecution* self, int32_t heightRelation);
void WideStrCpy_0053ED60(wchar16* out, const wchar16* text);
void Goals_ShiftSlots_00547A00(int32_t a1, int32_t slot);
void Inventory_CloseSelector_0054C040();
int32_t Inventory_IsSelectorOpen_0054C060();
void Inventory_ClearIcons_0054C070(void* self);
void Inventory_RequestSlot_0054C1C0(int32_t slot);
void Sub_0054C200();
Vec2* Map_WorldToMap_0054CAB0(Vec2* out, float x, float z);
RadarIcon_t* RadarIcon_Find_0054DE80(const char* name);
Texture_t* TextureManager_t_GetWeaponIcon_00569130(TextureManager_t* self, int32_t collectableType);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
int32_t TriggerEntityEvent_005DFCC0(CEntity* entity, int32_t eventId);

extern CategoryColour g_CategoryColours_0069DFB8[kNumCategoryColours];
extern int32_t g_InventoryUnknown_006A4914;  // (?) only seen set to 1
extern int32_t g_LastSelectedSlot_006A4994;  // (?) only seen written
extern MapColour g_MapColours_006A5420[kNumMapColours];
extern float g_MaxNoiseRadius_006A5688;
extern uint32_t g_GameTimeMs_006ECE6C;
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock

extern int32_t g_CrosshairVisible_0075B110;
extern float g_Unknown_0075B118;  // (?) set by the player's post process, never negative
extern int32_t g_DrugFilterEnabled_0075B258;  // setting ENABLE_FILTER_DRUG
extern float g_DrugFilterTime_0075B25C;  // seconds
extern bool g_DrugFilterFadingIn_0075B260;  // (?)
extern uint8_t g_FreeAim_0076DE50[];

extern int32_t g_CountdownActive_0075B728;
extern int32_t g_CountdownMinutes_0075B72C;
extern int32_t g_CountdownSeconds_0075B730;

// Shake of the player camera.
extern int32_t g_Shaking_0076F244;
extern int32_t g_ShakeFramesLeft_0076F24C;
extern float g_ShakeFramesTotal_0076F250;
extern float g_ShakeAmplitude_0076F254;
extern float g_ShakeProgress_0076F258;  // (?)
extern bool g_BlendingBack_0076F525;    // (?)

extern char g_GoalKeys_0075C7F0[kNumGoals][16];
extern const wchar16* g_GoalTexts_0075C850[kNumGoals];
extern int32_t g_GoalsRefreshRequested_0075C9BC;
extern CText g_LevelText_0075FC88;

extern int32_t g_Unknown_0075CC30[8];

// Inventory. Slots 1 to 4 hold items; an empty slot 3 shows the fists.
extern int32_t g_Unknown_0075CDD0[4];
extern int32_t g_Unknown_0075CDE0;
extern int32_t g_Unknown_0075CDE4;
extern int32_t g_InventoryEnabled_0075CDE8;
extern int32_t g_InventoryEmpty_0075CDEC;  // no weapon in slots 1, 2 and 4
extern int32_t g_WeaponNameShown_0075CDF0;
extern wchar16 g_WeaponName_0075CDF4[128];
extern float g_Unknown_0075CEF4;
extern int32_t g_WeaponNameTimer_0075CEF8;  // (?)
extern int32_t g_Unknown_0075CEFC;
extern int32_t g_SlotRequested_0075CF00;
extern bool g_WeaponSwapActive_0075CF08;
extern bool g_WeaponSwapShown_0075CF09;
extern word_t g_WeaponSwapFirst_0075CF0C;
extern word_t g_WeaponSwapSecond_0075CF10;
extern int32_t g_Unknown_0075CF18;
extern int32_t g_SelectorOpen_0075CF1C;
extern int32_t g_Unknown_0075CF30;
extern int32_t g_SelectedPriority_0075CF34;
extern int32_t g_SelectedSlot_0075CF38;
extern int32_t g_Unknown_0075CF3C;
extern int32_t g_InventoryFirstUpdate_0075CF40;
extern int32_t g_InventoryChanged_0075CF44;
extern int32_t g_Unknown_0075CF48;
extern float g_Unknown_0075CF70;
extern int32_t g_PreviousSlot_0075CF74;
extern int32_t g_SlotJustSelected_0075CF7C;
extern int32_t g_IconsNeedUpdate_0075CF80;
extern CCollectable* g_SlotItems_0075CF84[4];
extern CCollectable* g_PreviousSlotItems_0075CF94[4];
extern float g_SlotSwitchTimer_0075CFA4;
extern TextureManager_t g_TextureManager_0075BDB8;

// Map.
extern CEntity* g_MarkerEntities_0075CFA8[kNumMarkers];
extern int32_t g_MarkerColours_0075CFD0[kNumMarkers];  // index in g_MapColours
extern float g_PlayerNoiseRadius_0075D018;
extern float g_PlayerNoiseRing_0075D01C;
extern float g_PlayerNoiseGrowth_0075D020;
extern int32_t g_PlayerNoiseStartAlpha_0075D030;
extern int32_t g_PlayerNoiseAlpha_0075D034;
extern void* g_MapData_0075D040[4];  // (?) always null in this version
extern int32_t g_NoiseActive_0075D090[kNumNoises];
extern Vec2 g_NoisePositions_0075D0D0[kNumNoises];
extern float g_NoiseScales_0075D150[kNumNoises];
extern float g_NoiseMaxRadii_0075D190[kNumNoises];
extern float g_NoiseRadii_0075D1D0[kNumNoises];
extern float g_NoiseGrowth_0075D210[kNumNoises];
extern int32_t g_NoiseAlphas_0075D250[kNumNoises];

extern EntityNode* g_EntityListHead_00757628;
extern EntityNode* g_EntityListIter_00757630;
}
// @abi 0x004103A7 eax()
// @abi 0x004C5540 void(s0,s1)
// @abi 0x004E08D0 eax()
// @abi 0x005248D0 eax(s0)
// @abi 0x00526970 eax(ecx)
// @abi 0x00536810 al(ecx,s0)
// @abi 0x0053ED60 void(s0,s1)
// @abi 0x00547A00 void(s0,s1)
// @abi 0x0054C040 void()
// @abi 0x0054C060 eax()
// @abi 0x0054C070 void(ecx)
// @abi 0x0054C1C0 void(s0)
// @abi 0x0054C200 void()
// @abi 0x0054CAB0 eax(s0,s1,s2)
// @abi 0x0054DE80 eax(s0)
// @abi 0x00569130 eax(ecx,s0)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x005DFCC0 eax(s0,s1)

// World position of an entity: the translation in the matrix of its clump's frame.
static const Vec3* EntityPosition(const CEntity* entity)
{
    return (const Vec3*)(AT(uint8_t*, entity->clump, 0) + 0x70);
}

// Shakes the player camera for 50 frames. Sets the same state as StartCameraShake_00415471.
// @fn 0x00411CDB void()
extern "C" void StartDefaultCameraShake_00411CDB()
{
    if (g_Shaking_0076F244 == 0 && !g_BlendingBack_0076F525) {
        g_ShakeProgress_0076F258 = 0.0f;
    }
    g_Shaking_0076F244 = 1;
    g_ShakeFramesTotal_0076F250 = 50.0f;
    g_ShakeFramesLeft_0076F24C = 50;
    g_ShakeAmplitude_0076F254 = 0.2f;
}

// Sets the colour of a named collectable category from bytes. False if there is no such name.
// @fn 0x00526F30 al(s0,s1:b,s2:b,s3:b)
extern "C" bool Collectable_SetCategoryColour_00526F30(const char* name, uint8_t r, uint8_t g, uint8_t b)
{
    const double kByteToUnit = 0.003921568859368563;  // 1/255 as a float

    for (int32_t i = 0; i < kNumCategoryColours; i++) {
        CategoryColour* colour = &g_CategoryColours_0069DFB8[i];
        if (strcmp(name, colour->name) == 0) {
            colour->r = (float)(r * kByteToUnit);
            colour->g = (float)(g * kByteToUnit);
            colour->b = (float)(b * kByteToUnit);
            colour->a = 1.0f;
            return true;
        }
    }
    return false;
}

// The second argument makes no difference: the original does the same in both cases.
// @fn 0x0053E040 void(s0,s1:b)
extern "C" void SetCrosshairVisible_0053E040(int32_t visible, bool)
{
    g_CrosshairVisible_0075B110 = visible > 0;
}

// Stores a value, at least 0.
// @fn 0x0053E070 void(s0)
extern "C" void Sub_0053E070(float value)
{
    g_Unknown_0075B118 = value < 0.0f ? 0.0f : value;
}

// From centred coordinates (y up) to screen coordinates 0..1 (y down), in place.
// @fn 0x0053E0D0 void(s0)
extern "C" void CentredToScreen_0053E0D0(Vec2* point)
{
    point->x = (float)(point->x + 0.5);
    point->y = (float)(0.5 - point->y);
}

// Switches the drugged screen filter (tranquillised, or looking at an entity) and notes when.
// Switching off does not store the 0; the fade-out may do that later (?).
// @fn 0x0053E4C0 void(s0)
extern "C" void SetDrugFilter_0053E4C0(int32_t enable)
{
    if (g_DrugFilterEnabled_0075B258 == enable) {
        return;
    }
    g_DrugFilterTime_0075B25C = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    if (enable != 0) {
        g_DrugFilterFadingIn_0075B260 = true;
        g_DrugFilterEnabled_0075B258 = enable;
    } else {
        g_DrugFilterFadingIn_0075B260 = false;
    }
}

// @fn 0x00434F26 eax()
extern "C" void* GetCrosshairData_00434F26()
{
    return g_FreeAim_0076DE50;
}

// Counts the timer down by one second, and tells the player's script when it runs out.
// @fn 0x005417E0 void()
extern "C" void UpdateCountdownTimer_005417E0()
{
    if (GetFrontendMode_004103A7() != kFrontendInGame || g_Paused_0078949C != 0 || g_Unknown_0076E5B3
        || g_CountdownActive_0075B728 == 0) {
        return;
    }
    if (--g_CountdownSeconds_0075B730 != -1) {
        return;
    }
    if (--g_CountdownMinutes_0075B72C == -1) {
        g_CountdownMinutes_0075B72C = 0;
        g_CountdownSeconds_0075B730 = 0;
        TriggerEntityEvent_005DFCC0(g_Player_00789490, kEventCountdownExpired);
    } else {
        g_CountdownSeconds_0075B730 = 59;
    }
}

// Part of unloading a level.
// @fn 0x00541E80 void()
extern "C" void Sub_00541E80()
{
    SetDrugFilter_0053E4C0(0);
    for (int32_t i = 0; i < 8; i++) {
        g_Unknown_0075CC30[i] = 0;
    }
}

// Removes the goal with this text key and closes the gap.
// @fn 0x00547B50 void(s0)
extern "C" void Goals_Remove_00547B50(const char* key)
{
    for (int32_t i = 0; i < kNumGoals; i++) {
        if (strcmp(g_GoalKeys_0075C7F0[i], key) == 0) {
            g_GoalKeys_0075C7F0[i][0] = '\0';
            g_GoalTexts_0075C850[i] = nullptr;
            Goals_ShiftSlots_00547A00(1, i);
            return;
        }
    }
}

// @fn 0x00547BD0 void()
extern "C" void Goals_Clear_00547BD0()
{
    for (int32_t i = 0; i < kNumGoals; i++) {
        g_GoalKeys_0075C7F0[i][0] = '\0';
        g_GoalTexts_0075C850[i] = nullptr;
    }
}

// Looks up the text of every goal again, in game or when a refresh was requested.
// The original clears the request only when it is already 0, so a request stays set.
// @fn 0x00547C00 void()
extern "C" void Goals_RefreshText_00547C00()
{
    if (g_GoalsRefreshRequested_0075C9BC == 0) {
        if (GetFrontendMode_004103A7() != kFrontendInGame) {
            return;
        }
        g_GoalsRefreshRequested_0075C9BC = 0;
    }
    for (int32_t i = 0; i < kNumGoals; i++) {
        if (g_GoalKeys_0075C7F0[i][0] != '\0') {
            g_GoalTexts_0075C850[i] = CText_GetText_0056B730(&g_LevelText_0075FC88, g_GoalKeys_0075C7F0[i], nullptr);
        }
    }
}

// The slot before this one. Going back from 0 gives 3, 2, 1, 4 and 0 again.
// @fn 0x0054BF70 eax(s0)
extern "C" int32_t GetPrevInventorySlot_0054BF70(int32_t slot)
{
    static const int32_t kPrevious[kNumWeaponSlots] = {3, 4, 1, 2, 0};
    return kPrevious[slot];
}

// The slot after this one: 0, 4, 1, 2, 3 and round again.
// @fn 0x0054BFB0 eax(s0)
extern "C" int32_t GetNextInventorySlot_0054BFB0(int32_t slot)
{
    static const int32_t kNext[kNumWeaponSlots] = {4, 2, 3, 0, 1};
    return kNext[slot];
}

// Selects a slot and opens the selector, with a sound if there is something to select.
// @fn 0x0054BFF0 void(s0)
extern "C" void Inventory_SelectSlot_0054BFF0(int32_t slot)
{
    if (g_InventoryEnabled_0075CDE8 == 0) {
        return;
    }
    g_SelectorOpen_0075CF1C = 1;
    g_SelectedSlot_0075CF38 = slot;
    g_Unknown_0075CF18 = 1;
    g_SlotJustSelected_0075CF7C = 1;
    if (g_InventoryEmpty_0075CDEC == 0) {
        cDMAudio_PlayFrontEndSound_004C5540(1, -1.0f);
    }
}

// The HUD icon of a collectable type. Also puts its name on screen if asked.
// @fn 0x0054C150 eax(s0,s1)
extern "C" Texture_t* GetWeaponIcon_0054C150(int32_t collectableType, int32_t showName)
{
    if (showName != 0) {
        g_WeaponNameTimer_0075CEF8 = 0;
        g_WeaponNameShown_0075CDF0 = 1;
        WideStrCpy_0053ED60(g_WeaponName_0075CDF4, Collectable_GetHudTexture_005248D0(collectableType));
    }
    return TextureManager_t_GetWeaponIcon_00569130(&g_TextureManager_0075BDB8, collectableType);
}

// @fn 0x0054C1E0 void(s0)
extern "C" void Inventory_ShowWeaponName_0054C1E0(int32_t collectableType)
{
    if (collectableType != kWeaponTypeFists) {
        GetWeaponIcon_0054C150(collectableType, 1);
    }
}

// Selects the previous slot that holds something.
// @fn 0x0054C230 void()
extern "C" void Inventory_SelectPrev_0054C230()
{
    int32_t slot = g_SelectedSlot_0075CF38;
    g_SlotSwitchTimer_0075CFA4 = 0.0f;
    g_LastSelectedSlot_006A4994 = slot;
    if (g_InventoryEnabled_0075CDE8 == 0) {
        return;
    }
    void** items = ((CInventory*)g_Player_00789490->inventory)->slots;
    for (int32_t i = 0; i < kNumWeaponSlots; i++) {
        slot = GetPrevInventorySlot_0054BF70(slot);
        if (items[slot] != nullptr) {
            break;
        }
    }
    g_LastSelectedSlot_006A4994 = slot;
    Inventory_SelectSlot_0054BFF0(slot);
}

// Selects the next slot that holds something.
// @fn 0x0054C290 void()
extern "C" void Inventory_SelectNext_0054C290()
{
    int32_t slot = g_SelectedSlot_0075CF38;
    g_SlotSwitchTimer_0075CFA4 = 0.0f;
    g_LastSelectedSlot_006A4994 = slot;
    if (g_InventoryEnabled_0075CDE8 == 0) {
        return;
    }
    void** items = ((CInventory*)g_Player_00789490->inventory)->slots;
    for (int32_t i = 0; i < kNumWeaponSlots; i++) {
        slot = GetNextInventorySlot_0054BFB0(slot);
        if (items[slot] != nullptr) {
            break;
        }
    }
    g_LastSelectedSlot_006A4994 = slot;
    Inventory_SelectSlot_0054BFF0(slot);
}

// The two stubs always say no in this version.
// @fn 0x0054C2F0 eax()
extern "C" int32_t Inventory_BlocksInput_0054C2F0()
{
    return ReturnZero_004E08D0() != 0 || Inventory_IsSelectorOpen_0054C060() != 0 || ReturnZero_004E08D0() != 0;
}

// Selects the slot this weapon belongs in. Class 5 keeps the selected slot, class 0 does nothing.
// @fn 0x0054C7E0 void(s0)
extern "C" void Inventory_SelectFromWeapon_0054C7E0(CCollectable* weapon)
{
    int32_t slot = CCollectable_GetSlotClass_00526970(weapon);
    if (slot == 0) {
        return;
    }
    if (slot != 5) {
        g_SelectedSlot_0075CF38 = slot;
    }
    Inventory_RequestSlot_0054C1C0(g_SelectedSlot_0075CF38);
    Sub_0054C200();
}

// @fn 0x0054C320 void()
extern "C" void Inventory_Reset_0054C320()
{
    g_Unknown_0075CEF4 = 0.0f;
    g_InventoryUnknown_006A4914 = 1;
    g_PreviousSlot_0075CF74 = 0;
    g_SlotJustSelected_0075CF7C = 0;
    g_IconsNeedUpdate_0075CF80 = 0;
    for (int32_t i = 0; i < 4; i++) {
        g_SlotItems_0075CF84[i] = nullptr;
    }
    for (int32_t i = 0; i < 4; i++) {
        g_PreviousSlotItems_0075CF94[i] = nullptr;
    }
    g_Unknown_0075CDE4 = 0;
    g_Unknown_0075CDE0 = 0;
    g_Unknown_0075CDD0[0] = 3;
    g_Unknown_0075CDD0[1] = 2;
    g_Unknown_0075CDD0[2] = 1;
    g_Unknown_0075CDD0[3] = 4;
    g_InventoryEnabled_0075CDE8 = 1;
    g_InventoryEmpty_0075CDEC = 1;
    g_WeaponNameShown_0075CDF0 = 0;
    g_WeaponName_0075CDF4[0] = 0;
    g_WeaponNameTimer_0075CEF8 = 0;
    g_Unknown_0075CEFC = 0;
    g_SlotRequested_0075CF00 = 0;
    g_WeaponSwapActive_0075CF08 = false;
    g_WeaponSwapShown_0075CF09 = false;
    g_WeaponSwapFirst_0075CF0C = 0;
    g_WeaponSwapSecond_0075CF10 = 0;
    g_Unknown_0075CF18 = 0;
    g_SelectorOpen_0075CF1C = 0;
    g_Unknown_0075CF30 = 1;
    g_SelectedPriority_0075CF34 = 3;
    g_SelectedSlot_0075CF38 = 3;
    g_Unknown_0075CF3C = 0;
    g_InventoryFirstUpdate_0075CF40 = 1;
    g_InventoryChanged_0075CF44 = 0;
    Inventory_CloseSelector_0054C040();
    Inventory_ClearIcons_0054C070(nullptr);  // does not use its argument
    g_Unknown_0075CF70 = 0.0f;
    g_Unknown_0075CF48 = 0;
}

// Colour number `index` of the map, always opaque.
// @fn 0x0054C820 void(s0,s1,s2,s3,s4)
extern "C" void Map_GetColour_0054C820(int32_t index, int32_t* r, int32_t* g, int32_t* b, int32_t* a)
{
    const MapColour* colour = &g_MapColours_006A5420[index];
    *r = colour->r;
    *g = colour->g;
    *b = colour->b;
    *a = 0xFF;
}

// Changes the map colour with this MAP_COLOR_* name. False if there is no such name.
// @fn 0x0054C860 al(s0,s1,s2,s3)
extern "C" bool Map_SetColourByName_0054C860(const char* name, int32_t r, int32_t g, int32_t b)
{
    for (int32_t i = 0; i < kNumMapColours; i++) {
        MapColour* colour = &g_MapColours_006A5420[i];
        if (strcmp(name, colour->name) == 0) {
            colour->r = r;
            colour->g = g;
            colour->b = b;
            return true;
        }
    }
    return false;
}

// Frees the map's data. The function that freed it is an empty stub in this version
// (the original still passes it the pointer).
// @fn 0x0054C9D0 void()
extern "C" void Map_Shutdown_0054C9D0()
{
    if (g_MapData_0075D040[0] != nullptr || g_MapData_0075D040[1] != nullptr) {
        ReturnZero_004E08D0();
    }
    g_MapData_0075D040[0] = nullptr;
    g_MapData_0075D040[1] = nullptr;
    if (g_MapData_0075D040[2] != nullptr || g_MapData_0075D040[3] != nullptr) {
        ReturnZero_004E08D0();
    }
    g_MapData_0075D040[2] = nullptr;
    g_MapData_0075D040[3] = nullptr;
}

// Forgets all noises on the map.
// @fn 0x0054CA50 void()
extern "C" void Map_Reset_0054CA50()
{
    g_PlayerNoiseRadius_0075D018 = 0.0f;
    g_PlayerNoiseRing_0075D01C = 0.0f;
    g_PlayerNoiseAlpha_0075D034 = g_PlayerNoiseStartAlpha_0075D030;
    g_PlayerNoiseGrowth_0075D020 = 0.0f;
    for (int32_t i = 0; i < 4; i++) {
        g_MapData_0075D040[i] = nullptr;
    }
    for (int32_t i = 0; i < kNumNoises; i++) {
        g_NoiseActive_0075D090[i] = 0;
        g_NoiseRadii_0075D1D0[i] = 0.0f;
        g_NoiseGrowth_0075D210[i] = 0.0f;
    }
}

// A length in the world as a length on the map, times scale.
// @fn 0x0054CC10 st0(s0,s1)
extern "C" float Map_ScaleLength_0054CC10(float length, float scale)
{
    Vec2 originOnMap;
    Vec2 endOnMap;
    const Vec2* origin = Map_WorldToMap_0054CAB0(&originOnMap, 0.0f, 0.0f);
    const Vec2* end = Map_WorldToMap_0054CAB0(&endOnMap, length, 0.0f);
    return (float)fabs(origin->x - end->x) * scale;
}

static bool IsDeadPed(const CEntity* entity)
{
    return (entity->classFlags & 0xF) == 0xF && entity->health <= 0.0f;
}

// Sort order of the blips, "self goes before other": dead peds, then other things, then peds,
// and the player last (on top).
// @fn 0x0054CEB0 al(ecx,s0)
extern "C" bool Map_CompareBlips_0054CEB0(const MapBlip* self, const MapBlip* other)
{
    bool otherDead = IsDeadPed(other->entity);
    uint32_t otherClass = other->entity->classFlags;
    uint32_t selfClass = self->entity->classFlags;

    if (IsDeadPed(self->entity)) {
        return !otherDead;
    }
    if (selfClass == kClassPlayer) {
        return !otherDead && otherClass != kClassPlayer;
    }
    if ((selfClass & 7) == 7) {
        return false;
    }
    return !otherDead && otherClass != kClassPlayer && (otherClass & 7) == 7;
}

// Where the player is compared with this position: 2 above it, 1 below it, 0 on the same level.
// @fn 0x0054CF90 eax(s0)
extern "C" int32_t Map_GetHeightRelation_0054CF90(const Vec3* position)
{
    const Vec3* player = EntityPosition(g_Player_00789490);
    if (player->y > position->y + 2.0) {
        return 2;
    }
    if (player->y < position->y - 2.0) {
        return 1;
    }
    return 0;
}

// Starts a noise ring in the first free slot, if there is one.
// @fn 0x0054CFF0 void(s0,s1,s2)
extern "C" void Map_AddNoise_0054CFF0(const Vec2* position, float maxRadius, float scale)
{
    for (int32_t i = 0; i < kNumNoises; i++) {
        if (g_NoiseActive_0075D090[i] == 0) {
            g_NoiseActive_0075D090[i] = 1;
            g_NoiseMaxRadii_0075D190[i] = maxRadius;
            g_NoisePositions_0075D0D0[i].x = position->x;
            g_NoisePositions_0075D0D0[i].y = position->y;
            g_NoiseScales_0075D150[i] = scale;
            g_NoiseRadii_0075D1D0[i] = 0.0f;
            g_NoiseGrowth_0075D210[i] = (float)((double)g_NoiseMaxRadii_0075D190[i] / g_MaxNoiseRadius_006A5688 * 4.0);
            g_NoiseAlphas_0075D250[i] = 70;
            return;
        }
    }
}

// @fn 0x0054D230 eax(s0)
extern "C" int32_t Map_IsMarked_0054D230(const CEntity* entity)
{
    for (int32_t i = 0; i < kNumMarkers; i++) {
        if (g_MarkerEntities_0075CFA8[i] == entity) {
            return 1;
        }
    }
    return 0;
}

// Gives the colour an entity was marked with. Returns 0 if it is not marked.
// @fn 0x0054D260 eax(s0,s1,s2,s3)
extern "C" int32_t Map_GetMarkerColour_0054D260(const CEntity* entity, int32_t* r, int32_t* g, int32_t* b)
{
    for (int32_t i = 0; i < kNumMarkers; i++) {
        if (g_MarkerEntities_0075CFA8[i] == entity) {
            *r = g_MapColours_006A5420[g_MarkerColours_0075CFD0[i]].r;
            *g = g_MapColours_006A5420[g_MarkerColours_0075CFD0[i]].g;
            *b = g_MapColours_006A5420[g_MarkerColours_0075CFD0[i]].b;
            return 1;
        }
    }
    return 0;
}

// Gives the map colour with this id as four bytes. Returns 0 if there is none.
// @fn 0x0054D2D0 eax(s0,s1)
extern "C" int32_t Map_GetColourById_0054D2D0(int32_t id, uint8_t* rgba)
{
    for (int32_t i = 0; i < kNumMapColours; i++) {
        const MapColour* colour = &g_MapColours_006A5420[i];
        if (colour->id == id) {
            rgba[0] = (uint8_t)colour->r;
            rgba[1] = (uint8_t)colour->g;
            rgba[2] = (uint8_t)colour->b;
            rgba[3] = 0xFF;
            return 1;
        }
    }
    return 0;
}

// Marks an entity on the map. Returns 0 if it is marked already or there is no room.
// @fn 0x0054D320 eax(s0,s1)
extern "C" int32_t Map_AddMarker_0054D320(CEntity* entity, int32_t colourIndex)
{
    for (int32_t i = 0; i < kNumMarkers; i++) {
        if (g_MarkerEntities_0075CFA8[i] == entity) {
            return 0;
        }
    }
    for (int32_t i = 0; i < kNumMarkers; i++) {
        if (g_MarkerEntities_0075CFA8[i] == nullptr) {
            g_MarkerEntities_0075CFA8[i] = entity;
            g_MarkerColours_0075CFD0[i] = colourIndex;
            return 1;
        }
    }
    return 0;
}

// Removes the marker of an entity, and those of triggers attached to it.
// @fn 0x0054D370 void(s0)
extern "C" void Map_RemoveMarker_0054D370(const CEntity* entity)
{
    for (int32_t i = 0; i < kNumMarkers; i++) {
        CEntity* marked = g_MarkerEntities_0075CFA8[i];
        bool remove = marked == entity;
        if (!remove && marked != nullptr && marked->classFlags == kClassTrigger) {
            const void* parent = ((CTrigger*)marked)->parent;
            remove = parent != nullptr && parent == entity;
        }
        if (remove) {
            g_MarkerEntities_0075CFA8[i] = nullptr;
        }
    }
}

// Moves the icon to a position in this many seconds, or at once if that is under a millisecond.
// @fn 0x0054D3D0 void(ecx,s0,s1)
extern "C" void RadarIcon_t_MoveTo_0054D3D0(RadarIcon_t* self, const float* position, float seconds)
{
    self->timeLeft = (int32_t)(seconds * 1000.0);
    if (self->timeLeft > 0) {
        self->mode = 1;
        for (int32_t i = 0; i < 4; i++) {
            self->target[i] = position[i];
        }
    } else {
        self->mode = 0;
        for (int32_t i = 0; i < 4; i++) {
            self->position[i] = position[i];
        }
    }
}

// std::push_heap step for sorting blips: moves `value` up from `hole`, not above `top`.
// @fn 0x0054D520 void(s0,s1,s2,s3:2)
extern "C" void Map_BlipPushHeap_0054D520(MapBlip* blips, int32_t hole, int32_t top, MapBlip value)
{
    while (top < hole) {
        int32_t parent = (hole - 1) / 2;
        if (!Map_CompareBlips_0054CEB0(&blips[parent], &value)) {
            break;
        }
        blips[hole] = blips[parent];
        hole = parent;
    }
    blips[hole] = value;
}

// Adds the execution areas near the player, on the same level, to the list of blips.
// @fn 0x0054D880 void(s0,s1)
extern "C" void Map_CollectExecutionAreas_0054D880(MapBlip* blips, int32_t* count)
{
    g_EntityListIter_00757630 = g_EntityListHead_00757628;
    while (g_EntityListIter_00757630 != nullptr) {
        CEntity* entity = g_EntityListIter_00757630->entity;
        if (entity == nullptr) {
            break;
        }
        if (entity->classFlags == (uint32_t)kClassExecutionArea) {
            int32_t heightRelation = Map_GetHeightRelation_0054CF90(EntityPosition(entity));
            if (EnvironmentalExecution_IsMarkerVisible_00536810((EnvironmentalExecution*)entity, heightRelation)
                && *count < kMaxExecutionBlips) {
                blips[*count].entity = entity;
                blips[*count].visible = 1;
                *count += 1;
            }
        }
        if (g_EntityListIter_00757630 != nullptr) {
            g_EntityListIter_00757630 = g_EntityListIter_00757630->next;
        }
    }
}

// Shows the noise an entity has made since the last time, and resets it.
// The original adds the same ring sixteen times, so it takes every free noise slot.
// @fn 0x0054D900 void(s0,s1,s2)
extern "C" void Map_AddEntityNoise_0054D900(CEntity* entity, const Vec2* position, float scale)
{
    if (entity == nullptr) {
        return;
    }
    uint32_t noise = AT(uint32_t, entity, 0x128);         // radius of the loudest noise
    uint8_t steadyNoise = AT(uint8_t, entity, 0x158);     // (?) not reset here
    if (noise == 0 && steadyNoise == 0) {
        return;
    }
    AT(uint32_t, entity, 0x128) = 0;
    float radius = (float)(noise > steadyNoise ? noise : steadyNoise);
    if (g_MaxNoiseRadius_006A5688 < radius) {
        radius = g_MaxNoiseRadius_006A5688;
    }
    for (int32_t i = 0; i < 16; i++) {
        Map_AddNoise_0054CFF0(position, radius, scale);
    }
}

// Places a script map icon.
// @fn 0x0054DF10 void(s0,s1)
extern "C" void RadarIcon_SetPosition_0054DF10(const char* name, const float* position)
{
    RadarIcon_t* icon = RadarIcon_Find_0054DE80(name);
    if (icon != nullptr) {
        for (int32_t i = 0; i < 4; i++) {
            icon->position[i] = position[i];
        }
    }
}
