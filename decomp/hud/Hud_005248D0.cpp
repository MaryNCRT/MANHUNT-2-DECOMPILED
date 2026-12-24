// HUD: the names of the collectables, the reader of the weapon swapper's layout file, and the blips of the radar map.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/EnvironmentalExecution.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/KeyFrameAnim_t.h"
#include "mh2/classes/KeyFrame_t.h"
#include "mh2/classes/WeaponSwapperLayout_t.h"

typedef uint16_t wchar16;

enum {
    // Class flags; the kinds of entity that are tested with HasClass have subclasses.
    kClassPedBits = 0x7,
    kClassHunter = 0x1F,
    kClassHelicopter = 0x181,
    kClassPlayer = 0x20F,
    kClassCollectable = 0x1001,
    kClassShot = 0x8001,
    kClassDoor = 0x60001,
    kClassSlidingDoor = 0x200001,
    kClassTrigger = 0x400001,
    kClassExecutionArea = (int32_t)0x80000001,

    kEntityFlagHidden = 0x800,      // (?) keeps the entity off the map
    kPedFlagBuddy = 0x10,           // (?)
    kPedFlagNotOnMap = 0x400000,    // (?)
    kPedFlag308Hostage = 1,         // (?)

    // CPed::pedState
    kPedStateCarryingBody = 0x12,
    kPedStateCarrying13 = 0x13,  // (?) also uses carriedEntity

    // Map_GetHeightRelation
    kSameLevel = 0,
    kPlayerAbove = 2,

    // Index in the table of MAP_COLOR_* colours.
    kColourCyan = 7,
    kColourHunterIdle = 8,
    kColourHunterSuspicious = 9,
    kColourHunterAware = 10,
    kColourHunterFrozen = 11,
    kColourHunterDeaf = 12,
    kColourDead = 13,
    kColourHostage = 14,
    kColourTranqed = 15,
    kColourExecutionArea = 16,
    kColourBuddy = 17,
    kColourBuddyInSafezone = 18,
    kColourNoise = 19,
    kColourPlayer = 23,

    // The layout file has every setting for the large and the small swapper.
    kLarge = 0,
    kSmall = 1,
};

extern "C" {
int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void ParseRect_004349B8(float* rect);
Matrix* CEntity_GetWorldMatrix_00434B3C(CEntity* self);
void Vec2Normalise_0048BE70(Vec2* self);
uint8_t CAutoPed_GetAlertLevelPercent_0051D880(CAutoPed* self);
int32_t CAutoPed_IsHiding_0051E630(CAutoPed* self);
uint8_t IsPlayerSpotted_00537490();
void TextScript_SkipToken_0053F310();
word_t SaveProfile_t_GetDifficulty_00547CC0();
void Map_GetColour_0054C820(int32_t index, int32_t* r, int32_t* g, int32_t* b, int32_t* a);
Vec2* Map_WorldToMap_0054CAB0(Vec2* out, float x, float z);
float Map_ScaleLength_0054CC10(float length, float scale);
void Map_DrawNoiseRing_0054CC70(const Vec2* position, float radius, int32_t alpha, float scale);
int32_t Map_GetHeightRelation_0054CF90(const Vec3* position);
float Map_GetPlayerNoise_0054CFE0();
int32_t Map_IsMarked_0054D230(const CEntity* entity);
int32_t Map_GetMarkerColour_0054D260(const CEntity* entity, int32_t* r, int32_t* g, int32_t* b);
void Map_RemoveMarker_0054D370(const CEntity* entity);
float DirectionToDegrees_0054D5A0(float x, float y, float z);
void Map_DrawArrowBlip_0054D660(int32_t mapFixed, int32_t heightRelation, const Vec2* position, const Vec3* direction,
                                bool dead, float scale, float mapRotation, uint32_t rgba);
void Map_AddEntityNoise_0054D900(CEntity* entity, const Vec2* position, float scale);
void WeaponSwapperLayout_t_SetPosition_005506B0(WeaponSwapperLayout_t* self, const float* rect);
void WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(WeaponSwapperLayout_t* self, const float* rect, word_t index);
void KeyFrameAnim_t_AddKey_00552ED0(KeyFrameAnim_t* self, const KeyFrame_t* key);
void WeaponSwapperLayout_t_SetNextWeaponRect_00556160(WeaponSwapperLayout_t* self, const float* rect, word_t index);
void WeaponSwapperLayout_t_SetNubRect_00556190(WeaponSwapperLayout_t* self, const float* rect, word_t index);
void WeaponSwapperLayout_t_SetLeftBankOffset_005561C0(WeaponSwapperLayout_t* self, const float* offset);
void WeaponSwapperLayout_t_SetWaitScale_005561E0(WeaponSwapperLayout_t* self, const float* scale);
void WeaponSwapperLayout_t_SetNubAlphaFreq_00556200(WeaponSwapperLayout_t* self, float frequency);
KeyFrameAnim_t* WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(WeaponSwapperLayout_t* self, word_t index);
KeyFrameAnim_t* WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(WeaponSwapperLayout_t* self, int32_t index);
KeyFrameAnim_t* WeaponSwapperLayout_t_GetScaleInAnim_005562B0(WeaponSwapperLayout_t* self, word_t index);
KeyFrameAnim_t* WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(WeaponSwapperLayout_t* self, word_t index);
void ParseRectAndExtra_00559590(KeyFrame_t* key);
WeaponSwapperLayout_t* WeaponSwapperLayout_t_Ctor_0055A370(WeaponSwapperLayout_t* self);
void WeaponSwapperLayout_t_Dtor_0055A480(WeaponSwapperLayout_t* self);
wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void* Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
void CIm_t_SetRotation_00608960(float degrees);

// Sizes of the map blips, from the settings file.
extern float g_ExecutionAreaBlipSize_006A4E9C;
extern float g_HunterBlipSize_006A4F1C;
extern float g_AboveBelowBlipSize_006A5678;
extern float g_PlayerBlipSize_006A567C;
extern float g_LocationBlipSize_006A5680;
extern float g_PickupBlipSize_006A5684;
extern float g_MaxNoiseRadius_006A5688;

// Switches for what the map shows. The first five are 1 and never written.
extern int32_t g_UseAlertAlpha_006A568C;     // (?) 0 makes hunters opaque on difficulty 0
extern int32_t g_ShowDirections_006A5690;    // draw peds as arrows
extern int32_t g_ShowPlayer_006A5694;
extern int32_t g_ShowHunters_006A5698;
extern int32_t g_ShowHiddenHunters_006A569C;
extern int32_t g_ShowHunterNoise_0075D054;   // starts as 0, set at 005DAB50
extern int32_t g_ShowGlow_0075D058;          // (?) a large faint dot over the blip; never written, so 0

extern uint32_t g_FrameDeltaMs_006ECE5C;

extern char g_ScriptToken_0075A448[];
extern const char* g_ScriptCursor_0075B0E0;
extern CPed* g_PedWithFlag10_0075B784;

extern void* g_MapDeadTexture_0075BF4C;  // also used as a plain dot
extern void* g_MapPickupTexture_0075BF50;
extern void* g_MapExecutionAreaTexture_0075BF58;
extern void* g_MapAboveBelowTexture_0075BF5C;
extern void* g_MapHelicopterTexture_0075BF68;

// Where the radar is on the screen, and what it shows.
extern int32_t g_MapFixed_0075CFF8;  // 1: the whole map, 0: a radar that turns around the player
extern float g_RadarCentreX_0075CFFC;
extern float g_RadarCentreY_0075D000;
extern float g_RadarWidth_0075D004;
extern float g_RadarHeight_0075D008;
extern float g_RadarMapWidth_0075D00C;  // the part of the map shown
extern float g_RadarMapHeight_0075D010;
extern float g_RadarRotation_0075D014;  // degrees

// The noise ring around the player.
extern float g_PlayerNoiseRadius_0075D018;
extern float g_PlayerNoiseRing_0075D01C;
extern float g_PlayerNoiseGrowth_0075D020;
extern int32_t g_PlayerNoiseStartAlpha_0075D030;
extern int32_t g_PlayerNoiseAlpha_0075D034;

extern WeaponSwapperLayout_t* g_WeaponSwapperLayout_0075F054;
extern CText g_GlobalText_0075FC9C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern uint8_t g_0079D0E4;  // (?) set while rotated or free sprites are drawn
}
// @abi 0x00411EE7 eax(ecx)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x004349B8 void(s0)
// @abi 0x00434B3C eax(ecx)
// @abi 0x0048BE70 void(ecx)
// @abi 0x0051D880 al(ecx)
// @abi 0x0051E630 eax(ecx)
// @abi 0x00537490 al()
// @abi 0x0053F310 void()
// @abi 0x00547CC0 eax()
// @abi 0x0054C820 void(s0,s1,s2,s3,s4)
// @abi 0x0054CAB0 eax(s0,s1,s2)
// @abi 0x0054CC10 st0(s0,s1)
// @abi 0x0054CC70 void(s0,s1,s2,s3)
// @abi 0x0054CF90 eax(s0)
// @abi 0x0054CFE0 st0()
// @abi 0x0054D230 eax(s0)
// @abi 0x0054D260 eax(s0,s1,s2,s3)
// @abi 0x0054D370 void(s0)
// @abi 0x0054D5A0 st0(s0,s1,s2)
// @abi 0x0054D660 void(s0,s1,s2,s3,s4:b,s5,s6,s7)
// @abi 0x0054D900 void(s0,s1,s2)
// @abi 0x005506B0 void(ecx,s0)
// @abi 0x005506D0 void(ecx,s0,s1)
// @abi 0x00552ED0 void(ecx,s0)
// @abi 0x00556160 void(ecx,s0,s1)
// @abi 0x00556190 void(ecx,s0,s1)
// @abi 0x005561C0 void(ecx,s0)
// @abi 0x005561E0 void(ecx,s0)
// @abi 0x00556200 void(ecx,s0)
// @abi 0x00556270 eax(ecx,s0)
// @abi 0x00556290 eax(ecx,s0)
// @abi 0x005562B0 eax(ecx,s0)
// @abi 0x005562D0 eax(ecx,s0)
// @abi 0x00559590 void(s0)
// @abi 0x0055A370 eax(ecx)
// @abi 0x0055A480 void(ecx)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005C0880 void(ecx)
// @abi 0x00608960 void(s0)

// ---- Collectable names --------------------------------------------------------------------------

// The name of a collectable type in the player's language, or null for a type without one.
// @fn 0x005248D0 eax(s0)
extern "C" wchar16* Collectable_GetHudTexture_005248D0(int32_t collectableType)
{
    const char* key;
    switch (collectableType) {
    case 0x02: key = "GASTANK"; break;
    case 0x06: key = "TORCH"; break;
    case 0x08:
    case 0x09: key = "PAINKIL"; break;
    case 0x10: key = "FISTS"; break;
    case 0x12: key = "KNIFE"; break;
    case 0x13: key = "G_SHARD"; break;
    case 0x16: key = "BOTTLE"; break;
    case 0x18: key = "MEAT_C"; break;
    case 0x1A: key = "CROWBAR"; break;
    case 0x1B: key = "SICKLE"; break;
    case 0x1C: key = "NITSTIK"; break;
    case 0x1E: key = "AXE"; break;
    case 0x1F: key = "ICE_PIK"; break;
    case 0x20: key = "MACHETE"; break;
    case 0x21: key = "BLAKJAK"; break;
    case 0x22: key = "PLIERS"; break;
    case 0x23: key = "MBASBAT"; break;
    case 0x24: key = "WBASBAT"; break;
    case 0x25: key = "FIREAXE"; break;
    case 0x27: key = "BAT_SPI"; break;
    case 0x28: key = "REVLVR"; break;
    case 0x29: key = "GLOCK"; break;
    case 0x2C: key = "UZI"; break;
    case 0x2D: key = "UZI_TOR"; break;
    case 0x2E: key = "SHOTGUN"; break;
    case 0x2F: key = "SHO_TOR"; break;
    case 0x30: key = "D_EAGLE"; break;
    case 0x31: key = "COLT_C"; break;
    case 0x32: key = "SNI_RIF"; break;
    case 0x33: key = "TRANQ_R"; break;
    case 0x34: key = "SAWNOFF"; break;
    case 0x3A: key = "BRICK"; break;
    case 0x3C: key = "PLA_BAG"; break;
    case 0x48:
    case 0x55: key = "KEY"; break;
    case 0x53: key = "DOLL"; break;
    case 0x5A:
    case 0x6E: key = "CHAINSW"; break;
    case 0x5B: key = "NAILGUN"; break;
    case 0x5C: key = "WIRE"; break;
    case 0x5D: key = "CAN"; break;
    case 0x5E:
    case 0x62: key = "SPIKE"; break;
    case 0x5F: key = "SSNIRIF"; break;
    case 0x60: key = "PIG_SHA"; break;
    case 0x61: key = "PIG_WIR"; break;
    case 0x63: key = "HAMMER"; break;
    case 0x64: key = "DOLL_1"; break;
    case 0x65: key = "DOLL_2"; break;
    case 0x66: key = "DOLL_3"; break;
    case 0x67: key = "HEAD"; break;
    case 0x68: key = "NAILS"; break;
    case 0x69: key = "SHELLS"; break;
    case 0x6A: key = "HB_BUL"; break;
    case 0x6B: key = "A_CLIP"; break;
    case 0x6C: key = "TDARTS"; break;
    case 0x6D: key = "RIFLE_A"; break;
    case 0x6F: key = "DVTAPE"; break;
    case 0x70: key = "HANDCAM"; break;
    case 0x71: key = "SYRINGE"; break;
    case 0x72: key = "SHOVEL"; break;
    case 0x73: key = "SLEDGEH"; break;
    case 0x74: key = "STUNPRO"; break;
    case 0x75: key = "PEN"; break;
    case 0x76: key = "ACIDBOT"; break;
    case 0x77: key = "1HFIREA"; break;
    case 0x78: key = "2HFIREA"; break;
    case 0x79: key = "CUTTHRO"; break;
    case 0x7A: key = "BLOWTOR"; break;
    case 0x7B: key = "MACE"; break;
    case 0x7C: key = "HEDGETR"; break;
    case 0x7D: key = "METALHK"; break;
    case 0x7E: key = "CIRCSAW"; break;
    case 0x7F: key = "FLAREG"; break;
    case 0x80: key = "FLARE_A"; break;
    case 0x81: key = "NOOSE"; break;
    case 0x82: key = "CAMERA"; break;
    case 0x83: key = "CROSSBW"; break;
    case 0x84: key = "CROSS_A"; break;
    case 0x85: key = "CROSSAR"; break;
    case 0x86: key = "NEWSPAP"; break;
    case 0x87: key = "MILKBOT"; break;
    case 0x88: key = "DILDO"; break;
    case 0x89: key = "KATANA"; break;
    case 0x8A: key = "HACKSAW"; break;
    case 0x8B: key = "GOLFBAL"; break;
    case 0x8C: key = "CASHBUN"; break;
    case 0x8D: key = "PORN"; break;
    case 0x8E: key = "MATCHBK"; break;
    default: return nullptr;
    }
    return CText_GetText_0056B730(&g_GlobalText_0075FC9C, key, nullptr);
}

// ---- Layout of the weapon swapper ---------------------------------------------------------------

static void ReadToken()
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", g_ScriptToken_0075A448);
    TextScript_SkipToken_0053F310();
}

static bool TokenIs(const char* name)
{
    return strcmp(g_ScriptToken_0075A448, name) == 0;
}

static void ParseFloat(float* out)
{
    sscanf(g_ScriptCursor_0075B0E0, "%f", out);
    TextScript_SkipToken_0053F310();
}

// Reads one animation key. The defaults are for numbers that are missing.
static void ParseKey(KeyFrame_t* key)
{
    key->offsetX = 0.0f;
    key->offsetY = 0.0f;
    key->time = 0.0f;
    key->scaleX = 1.0f;
    key->scaleY = 1.0f;
    ParseRectAndExtra_00559590(key);
}

// Makes a new layout for the weapon swapper and reads it from the text script, up to <END>.
// @fn 0x0055A550 void()
extern "C" void WeaponSwapperLayout_t_OnToken_0055A550()
{
    WeaponSwapperLayout_t* old = g_WeaponSwapperLayout_0075F054;
    if (old != nullptr) {
        WeaponSwapperLayout_t_Dtor_0055A480(old);
        Mem_Free_00580EF0(old);
    }
    // 0x144 bytes in the original
    WeaponSwapperLayout_t* layout = (WeaponSwapperLayout_t*)Mem_Alloc_00580ED0(sizeof(WeaponSwapperLayout_t));
    g_WeaponSwapperLayout_0075F054 = layout != nullptr ? WeaponSwapperLayout_t_Ctor_0055A370(layout) : nullptr;

    for (ReadToken(); !TokenIs("<END>"); ReadToken()) {
        float rect[4];
        KeyFrame_t key;

        if (TokenIs("POSITIONING")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetPosition_005506B0(g_WeaponSwapperLayout_0075F054, rect);
        }

        if (TokenIs("LG_CURRENT_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(g_WeaponSwapperLayout_0075F054, rect, kLarge);
        } else if (TokenIs("LG_NEXT_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetNextWeaponRect_00556160(g_WeaponSwapperLayout_0075F054, rect, kLarge);
        } else if (TokenIs("SM_CURRENT_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(g_WeaponSwapperLayout_0075F054, rect, kSmall);
        } else if (TokenIs("SM_NEXT_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetNextWeaponRect_00556160(g_WeaponSwapperLayout_0075F054, rect, kSmall);
        } else if (TokenIs("LG_CONTROL_NUB")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetNubRect_00556190(g_WeaponSwapperLayout_0075F054, rect, kLarge);
        } else if (TokenIs("SM_CONTROL_NUB")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetNubRect_00556190(g_WeaponSwapperLayout_0075F054, rect, kSmall);
        } else if (TokenIs("LEFT_BANK_OFFSET")) {
            float offset[2] = {0.0f, 0.0f};
            ParseFloat(&offset[0]);
            ParseFloat(&offset[1]);
            WeaponSwapperLayout_t_SetLeftBankOffset_005561C0(g_WeaponSwapperLayout_0075F054, offset);
        } else if (TokenIs("WAIT_STATE_SCALE")) {
            float scale[2] = {0.0f, 0.0f};
            ParseFloat(&scale[0]);
            ParseFloat(&scale[1]);
            WeaponSwapperLayout_t_SetWaitScale_005561E0(g_WeaponSwapperLayout_0075F054, scale);
        } else if (TokenIs("NUB_ALPHA_FREQ")) {
            float frequency;  // not set if the number is missing
            ParseFloat(&frequency);
            WeaponSwapperLayout_t_SetNubAlphaFreq_00556200(g_WeaponSwapperLayout_0075F054, frequency);
        } else if (TokenIs("LG_CURR_WEAPON_SCALEIN_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetScaleInAnim_005562B0(g_WeaponSwapperLayout_0075F054, kLarge), &key);
        } else if (TokenIs("SM_CURR_WEAPON_SCALEIN_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetScaleInAnim_005562B0(g_WeaponSwapperLayout_0075F054, kSmall), &key);
        } else if (TokenIs("LG_CURR_WEAPON_SCALEOUT_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(g_WeaponSwapperLayout_0075F054, kLarge), &key);
        } else if (TokenIs("SM_CURR_WEAPON_SCALEOUT_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetScaleOutAnim_005562D0(g_WeaponSwapperLayout_0075F054, kSmall), &key);
        } else if (TokenIs("LG_CURR_WEAPON_SWIVL_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(g_WeaponSwapperLayout_0075F054, kLarge), &key);
        } else if (TokenIs("LG_NEXT_WEAPON_SWIVL_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(g_WeaponSwapperLayout_0075F054, kLarge), &key);
        } else if (TokenIs("SM_CURR_WEAPON_SWIVL_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetCurrentSwivelAnim_00556270(g_WeaponSwapperLayout_0075F054, kSmall), &key);
        } else if (TokenIs("SM_NEXT_WEAPON_SWIVL_ANM")) {
            ParseKey(&key);
            KeyFrameAnim_t_AddKey_00552ED0(
                WeaponSwapperLayout_t_GetNextSwivelAnim_00556290(g_WeaponSwapperLayout_0075F054, kSmall), &key);
        }
    }
}

// ---- Map ----------------------------------------------------------------------------------------

static bool HasClass(uint32_t classFlags, uint32_t entityClass)
{
    return (classFlags & entityClass) == entityClass;
}

// The frame of an entity's clump.
static Frame_t* EntityFrame(const CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

// The translation in the frame's local matrix.
static const Vec3* LocalPosition(const Frame_t* frame)
{
    return (const Vec3*)frame->local.m[3];
}

static void UpdateWorldMatrix(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// Draws a square sprite with its centre at this position, narrowed for the shape of the screen.
static void DrawCentredSprite(const Vec2* position, float size, int32_t r, int32_t g, int32_t b, int32_t alpha,
                              void* texture)
{
    double halfSize = size * 0.5;
    float halfSizeX = (float)(halfSize * g_ScreenHeight_0079BF40 / g_ScreenWidth_0079BF3C);
    CIm_t_DrawSprite_0042041B(position->x - halfSizeX, position->y - (float)halfSize, size, size, r, g, b, alpha,
                              texture, true, 0, 0);
}

// Lets the ring around the player grow to the radius of his noise, then fades it, and draws it.
static void UpdatePlayerNoise(const Vec2* position, float frames, float scale)
{
    float maxRadius = g_MaxNoiseRadius_006A5688;
    float noise = Map_GetPlayerNoise_0054CFE0();
    if (g_PlayerNoiseRadius_0075D018 == 0.0f || noise > g_PlayerNoiseRadius_0075D018) {
        g_PlayerNoiseRadius_0075D018 = noise;
        g_PlayerNoiseAlpha_0075D034 = g_PlayerNoiseStartAlpha_0075D030;
        g_PlayerNoiseGrowth_0075D020 = (float)((double)noise / maxRadius * 10.0);
    } else {
        if (g_PlayerNoiseRing_0075D01C < g_PlayerNoiseRadius_0075D018) {
            g_PlayerNoiseRing_0075D01C =
                (float)((double)g_PlayerNoiseGrowth_0075D020 * frames + g_PlayerNoiseRing_0075D01C);
        } else {
            g_PlayerNoiseAlpha_0075D034 += (int32_t)(frames * -20.0);
            if (g_PlayerNoiseAlpha_0075D034 < 0) {
                g_PlayerNoiseRadius_0075D018 = 0.0f;
                g_PlayerNoiseAlpha_0075D034 = g_PlayerNoiseStartAlpha_0075D030;
                g_PlayerNoiseRing_0075D01C = 0.0f;
            }
        }
        if (g_PlayerNoiseRing_0075D01C > g_PlayerNoiseRadius_0075D018) {
            g_PlayerNoiseRing_0075D01C = g_PlayerNoiseRadius_0075D018;
        }
    }
    if (g_PlayerNoiseRing_0075D01C > 0.0f) {
        Map_DrawNoiseRing_0054CC70(position, g_PlayerNoiseRing_0075D01C, g_PlayerNoiseAlpha_0075D034, scale);
    }
}

// Draws one entity on the map, with its noise. On the radar, things beyond the edge are drawn at the
// edge, up to twice as far away as the edge, or up to 1000 if they are marked; the rest is left out.
// The marker of a ped that has died is removed.
// @fn 0x0054E1B0 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9)
extern "C" void Map_DrawBlip_0054E1B0(CEntity* entity, int32_t r, int32_t g, int32_t b, int32_t alpha, int32_t showBlip,
                                      int32_t showNoise, int32_t asArrow, int32_t showGlow, int32_t marked)
{
    const double kDegreesToRadians = 0.01745299994945526;  // 0.017453 as a float

    uint32_t classFlags = entity->classFlags;
    bool dead = HasClass(classFlags, kClassPedBits) && entity->health <= 0.0f;
    if (marked != 0 && dead) {
        Map_RemoveMarker_0054D370(entity);
        return;
    }

    // A trigger is shown where the entity is that it moves with.
    Frame_t* frame = EntityFrame(entity);
    int32_t heightRelation = Map_GetHeightRelation_0054CF90(LocalPosition(frame));
    float worldX;
    float worldZ;
    const CEntity* parent = classFlags == kClassTrigger ? (const CEntity*)((CTrigger*)entity)->parent : nullptr;
    if (parent != nullptr) {
        const Vec3* parentPosition = LocalPosition(EntityFrame(parent));
        worldX = parentPosition->x;
        worldZ = parentPosition->z;
        heightRelation = Map_GetHeightRelation_0054CF90(parentPosition);
    } else {
        UpdateWorldMatrix(frame);
        worldX = frame->world.m[3][0];
        worldZ = frame->world.m[3][2];
    }
    Vec2 mapPosition;
    Vec2 position = *Map_WorldToMap_0054CAB0(&mapPosition, worldX, worldZ);

    float scale = 1.0f;
    void* texture = nullptr;
    float rotation = 0.0f;
    // The original only sets these two for the radar. On the fixed map it uses what is in their
    // place, which is the last argument.
    int32_t blipAlpha = marked;
    float blipSize;
    memcpy(&blipSize, &marked, sizeof(blipSize));

    if (g_MapFixed_0075CFF8 == 0) {
        const Vec3* playerPosition = LocalPosition(EntityFrame(g_Player_00789490));
        Vec2 playerOnMap;
        Map_WorldToMap_0054CAB0(&playerOnMap, playerPosition->x, playerPosition->z);
        Vec2 offset;
        offset.x = position.x - playerOnMap.x;
        offset.y = position.y - playerOnMap.y;
        position = offset;

        float distance = (float)sqrt((float)((double)offset.x * offset.x + (double)offset.y * offset.y));
        float edge = (float)(g_RadarMapWidth_0075D00C * 0.5);
        float maxDistance = marked != 0 ? 1000.0f : g_RadarMapWidth_0075D00C;
        if (maxDistance < distance) {
            return;
        }

        if (asArrow != 0) {
            if (edge <= distance) {
                distance = edge;
            }
        } else {
            bool isPickup = HasClass(entity->classFlags, kClassCollectable);
            texture = isPickup ? g_MapPickupTexture_0075BF50 : g_MapDeadTexture_0075BF4C;
            if (!(edge > distance)) {
                blipSize = 5.8f;
                distance = edge;
            } else if (marked == 0) {
                blipSize = 3.2f;
            } else if (heightRelation != kSameLevel) {
                texture = g_MapAboveBelowTexture_0075BF5C;
                if (heightRelation == kPlayerAbove) {
                    rotation = 180.0f;
                }
                blipSize = g_AboveBelowBlipSize_006A5678;
            } else {
                blipSize = isPickup ? g_PickupBlipSize_006A5684 : g_LocationBlipSize_006A5680;
            }
        }

        // Turn the direction with the radar, and scale the distance to the screen.
        if (offset.x != 0.0f || offset.y != 0.0f) {
            Vec2Normalise_0048BE70(&position);
        }
        double degrees = DirectionToDegrees_0054D5A0(position.x, 0.0f, -position.y);
        float angle = (float)((degrees + g_RadarRotation_0075D014 + 90.0) * kDegreesToRadians);
        float cosine = (float)cos(angle);
        position.x = cosine * distance;
        float sine = (float)sin(angle);
        position.y = sine * distance;
        position.x = (float)((double)position.x * g_RadarWidth_0075D004 / g_RadarMapWidth_0075D00C);
        position.y = (float)((double)g_RadarHeight_0075D008 * position.y / g_RadarMapHeight_0075D010);
        position.x = position.x + g_RadarCentreX_0075CFFC;
        position.y = position.y + g_RadarCentreY_0075D000;
        scale = g_RadarHeight_0075D008 / g_RadarMapHeight_0075D010;
        blipAlpha = alpha;
    }

    classFlags = entity->classFlags;
    if (classFlags == (uint32_t)kClassExecutionArea) {
        float size = Map_ScaleLength_0054CC10(g_ExecutionAreaBlipSize_006A4E9C, scale);
        DrawCentredSprite(&position, size, r, g, b, blipAlpha, g_MapExecutionAreaTexture_0075BF58);
        return;
    }
    if (classFlags == kClassHelicopter) {
        void* helicopterTexture = g_MapHelicopterTexture_0075BF68;
        float size = Map_ScaleLength_0054CC10(g_HunterBlipSize_006A4F1C + g_HunterBlipSize_006A4F1C, scale);
        float halfSize = (float)(size * 0.5);
        UpdateWorldMatrix(frame);
        float degrees = DirectionToDegrees_0054D5A0(frame->world.m[2][0], 0.0f, -frame->world.m[2][2]);
        if (g_MapFixed_0075CFF8 == 0) {
            degrees = degrees + g_RadarRotation_0075D014;
        }
        CIm_t_SetRotation_00608960(degrees);
        g_0079D0E4 = 1;
        CIm_t_DrawSprite_0042041B(position.x - halfSize, position.y - halfSize, size, size, r, g, b, blipAlpha,
                                  helicopterTexture, false, 0, 0);
        g_0079D0E4 = 0;
        return;
    }

    float frames = 0.0f;  // since the last update, in steps of 30 ms
    if (g_Paused_0078949C == 0 && !g_Unknown_0076E5B3) {
        uint32_t elapsedMs = g_FrameDeltaMs_006ECE5C;
        if (elapsedMs == 0) {
            elapsedMs = 1;
        }
        frames = (float)(elapsedMs / 30.0);
    }
    if (showNoise != 0) {
        if (HasClass(classFlags, kClassPlayer)) {
            UpdatePlayerNoise(&position, frames, scale);
        } else {
            Map_AddEntityNoise_0054D900(entity, &position, scale);
        }
    }

    if (showBlip != 0 && blipAlpha > 0) {
        if (asArrow != 0) {
            Vec4 direction = *(const Vec4*)CEntity_GetWorldMatrix_00434B3C(entity)->m[2];
            uint32_t rgba = (uint32_t)(uint8_t)r | (uint32_t)(uint8_t)g << 8 | (uint32_t)(uint8_t)b << 16
                            | (uint32_t)(uint8_t)alpha << 24;
            Map_DrawArrowBlip_0054D660(g_MapFixed_0075CFF8, heightRelation, &position, (const Vec3*)&direction, dead,
                                       scale, g_RadarRotation_0075D014, rgba);
        } else if (entity->classFlags == kClassPlayer) {
            float size = Map_ScaleLength_0054CC10(g_PlayerBlipSize_006A567C, scale);
            DrawCentredSprite(&position, size, r, g, b, blipAlpha, g_MapDeadTexture_0075BF4C);
        } else {
            float size = Map_ScaleLength_0054CC10(blipSize, scale);
            if (rotation != 0.0f) {
                CIm_t_SetRotation_00608960(rotation);
            }
            DrawCentredSprite(&position, size, r, g, b, blipAlpha, texture);
        }
    }

    if (showGlow != 0) {
        float size = (float)(Map_ScaleLength_0054CC10(12.0f, scale) * 1.600000023841858);  // 1.6 as a float
        DrawCentredSprite(&position, size, r, g, b, 75, g_MapDeadTexture_0075BF4C);
    }
}

// The entity the player carries, if he is in this state.
static const void* CarriedInState(int32_t pedState)
{
    const CPlayer* player = g_Player_00789490;
    return player->pedState == pedState ? player->carriedEntity : nullptr;
}

// Map colour of a living hunter, or -1 for an AI state that is not shown.
static int32_t GetHunterColour(const CAutoPed* hunter, int32_t targetingState)
{
    if ((hunter->pedFlags & kPedFlagBuddy) != 0) {
        return kColourBuddy;
    }
    if ((hunter->flags308 & kPedFlag308Hostage) != 0) {
        return kColourHostage;
    }
    if (hunter->tranqHits != 0) {
        return kColourTranqed;
    }
    switch (targetingState) {
    case 0: return kColourHunterIdle;
    case 1: return kColourHunterSuspicious;
    case 2: return kColourHunterAware;
    case 3: return kColourHunterDeaf;
    default: return -1;
    }
}

// Draws a hunter that is alive. On the radar he fades with his alert level.
static void DrawLivingHunter(CAutoPed* hunter, int32_t visible)
{
    int32_t targetingState = hunter->targetingState;
    if (targetingState == 4) {
        return;
    }
    int32_t r, g, b, alpha;
    Map_GetColour_0054C820(kColourCyan, &r, &g, &b, &alpha);
    if ((hunter->pedFlags & kPedFlagNotOnMap) != 0) {
        return;
    }

    if ((hunter->flags & kEntityFlagHidden) != 0) {
        if (g_MapFixed_0075CFF8 == 0 || g_ShowHiddenHunters_006A569C == 0) {
            return;
        }
        Map_GetColour_0054C820(kColourHunterFrozen, &r, &g, &b, &alpha);
    } else {
        int32_t colour = GetHunterColour(hunter, targetingState);
        if (colour >= 0) {
            Map_GetColour_0054C820(colour, &r, &g, &b, &alpha);
        }
        if (g_MapFixed_0075CFF8 == 0) {
            alpha = CAutoPed_GetAlertLevelPercent_0051D880(hunter) * alpha / 100;
        }
        if (hunter == g_PedWithFlag10_0075B784 && CCharacter_IsInShadow_00411EE7(hunter) != 0) {
            Map_GetColour_0054C820(kColourBuddyInSafezone, &r, &g, &b, &alpha);
        }
        if (CAutoPed_IsHiding_0051E630(hunter) != 0) {
            alpha = 0;
        }
        int32_t difficulty = (int32_t)SaveProfile_t_GetDifficulty_00547CC0();
        if (g_UseAlertAlpha_006A568C == 0 && difficulty == 0) {
            alpha = 0xFF;
        }
        if (colour < 0) {
            return;
        }
    }
    Map_DrawBlip_0054E1B0(hunter, r, g, b, alpha, g_ShowHunters_006A5698, g_ShowHunterNoise_0075D054,
                          g_ShowDirections_006A5690 * visible, g_ShowGlow_0075D058, 0);
}

// Draws an entity on the map in the colour for its kind and state. `visible` is 1 for peds and for
// what shows without a marker.
// @fn 0x0054EBD0 void(s0,s1)
extern "C" void Map_DrawEntity_0054EBD0(CEntity* entity, int32_t visible)
{
    if (CarriedInState(kPedStateCarrying13) == entity || CarriedInState(kPedStateCarryingBody) == entity) {
        return;
    }

    if (entity->steadyNoiseRadius != 0) {
        Map_DrawBlip_0054E1B0(entity, 0xFF, 0xFF, 0xFF, 0xFF, 0, 1, g_ShowDirections_006A5690 * visible,
                              g_ShowGlow_0075D058, 0);
        entity->steadyNoiseRadius = 0;
    }

    int32_t r, g, b, alpha;
    if (Map_IsMarked_0054D230(entity) != 0) {
        Map_GetMarkerColour_0054D260(entity, &r, &g, &b);
        Map_DrawBlip_0054E1B0(entity, r, g, b, 0xFF, 1, 0, visible, 0, 1);
        return;
    }

    uint32_t classFlags = entity->classFlags;
    if (HasClass(classFlags, kClassPlayer)) {
        Map_GetColour_0054C820(kColourPlayer, &r, &g, &b, &alpha);
        int32_t asArrow = g_MapFixed_0075CFF8 == 1 ? g_ShowDirections_006A5690 * visible : 0;
        Map_DrawBlip_0054E1B0(entity, r, g, b, alpha, g_ShowPlayer_006A5694, 1, asArrow, 0, 0);
    } else if (classFlags == kClassHelicopter) {
        int32_t colour = IsPlayerSpotted_00537490() != 0 ? kColourHunterAware : kColourHunterIdle;
        Map_GetColour_0054C820(colour, &r, &g, &b, &alpha);
        Map_DrawBlip_0054E1B0(entity, r, g, b, alpha, 1, 0, g_ShowDirections_006A5690 * visible, 0, 0);
    } else if (HasClass(classFlags, kClassHunter)) {
        if (entity->health > 0.0f) {
            DrawLivingHunter((CAutoPed*)entity, visible);
        } else {
            Map_GetColour_0054C820(kColourDead, &r, &g, &b, &alpha);
            Map_DrawBlip_0054E1B0(entity, r, g, b, alpha, g_ShowHunters_006A5698, 0, 1, 0, 0);
        }
    } else if (HasClass(classFlags, kClassShot) || HasClass(classFlags, kClassDoor)
               || HasClass(classFlags, kClassSlidingDoor)) {
        Map_GetColour_0054C820(kColourNoise, &r, &g, &b, &alpha);
        Map_DrawBlip_0054E1B0(entity, r, g, b, alpha, 1, 1, 0, 0, 0);
    } else if (classFlags == (uint32_t)kClassExecutionArea) {
        Map_GetColour_0054C820(kColourExecutionArea, &r, &g, &b, &alpha);
        int32_t markerAlpha = ((EnvironmentalExecution*)entity)->markerAlpha;
        Map_DrawBlip_0054E1B0(entity, r, g, b, markerAlpha, 1, 0, 0, 0, 0);
    }
}
