// HUD: the bookend models of the execution screens, the inventory layout file, the crosshair, the list of goals,
// and the radar map (blip sizes, noise rings, arrows, script icons, sorting of the blips).
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CAnimBlendAssociation.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/FreeAim_t.h"
#include "mh2/classes/InvStatusLayout_t.h"
#include "mh2/classes/ModelEntry_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/RadarIcon_t.h"
#include "mh2/classes/String_t.h"

typedef uint16_t wchar16;

enum {
    kNumGoals = 6,
    kGoalKeySize = 16,
    kNumNoises = 16,
    kNumMapNodes = 128,  // the lookup does not check it

    kGoalsInsertFront = 0,
    kGoalsCloseGap = 1,

    kAnimFlagLinked = 1,
    kPlayerFlagNoCrosshair = 0x40000,  // (?)

    kIconStill = 0,
    kIconWander = 2,
    kIconPatrol = 3,

    // Where a hunter is on the map, seen from the player.
    kSameLevel = 0,
    kPlayerBelow = 1,
    kPlayerAbove = 2,
};

// Two animated models shown at the start and end of an execution (?).
struct BookendModels {
    int32_t unk_0;
    int32_t randomAngles[512];  // degrees, 0 or 180
    int32_t unk_804;
    float unk_808;
    float unk_80C;
    float unk_810;
    uint8_t unk_814;
    Clump_t* clumps[2];
    CAnimBlendAssociation* anims[2];
};
MH2_OFFSET(BookendModels, clumps, 0x818);
MH2_OFFSET(BookendModels, anims, 0x820);

// How the world of one level lies on its map picture of 512 x 512 pixels.
struct MapNode {
    float worldX1, worldZ1, worldX2, worldZ2;
    float mapX1, mapY1, mapX2, mapY2;  // pixels
    uint8_t unk_20[4];
};
MH2_SIZE(MapNode, 0x24);

// One entity to draw on the map.
struct MapBlip {
    CEntity* entity;
    uint8_t visible;  // (?) set to 1 for execution areas
    uint8_t unk_5[3];
};
MH2_SIZE(MapBlip, 8);

extern "C" {
float RandomFloat_00401040();
int32_t Vec3IsZero_0041A300(const Vec3* self);
void Hierarchy_t_UpdateMatrices_0041CC06(Hierarchy_t* self);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
float ACos_004226E0(float x);
void FreeAim_t_SetPlayerFaded_0042D516(FreeAim_t* self, uint8_t faded);
void* FindHierarchy_00432931(const char* name, const char* groupName, bool searchAll);
void ParseRect_004349B8(float* rect);
CAnimGroup_t* FindAnimGroup_004A3F90(const char* name);
CAnimBlendAssociation* CAnimBlendAssociation_CAnimBlendAssociation_004AA890(CAnimBlendAssociation* self, Clump_t* clump,
                                                                            void* hierarchy);
void CAnimBlendAssociation_Start_004AAB80(CAnimBlendAssociation* self, float startTime);
CAnimBlendAssociation* CAnimBlendClumpData_t_AddAssociation_004AB7B0(void* self, CAnimBlendAssociation* association,
                                                                     uint16_t flags, float startTime, float blendAmount);
void CAnimBlendClumpData_t_UpdateAnims_004AC860(void* self, Hierarchy_t* hierarchy, float timeStep, int32_t a3);
void CAnimBlendClumpData_t_UnlinkAll_004CD580(void* self);
void NullStub_004E1150();
void BuildSkinBoneBoxes_004E36D0(CEntity* entity, Clump_t* clump, void* clumpData);
int32_t CPed_HasFirearm_004F89A0(CPed* self);
int32_t CPed_IsHoldingThrowable_004F8A20(CPed* self);
void SetCrosshairVisible_0053E040(int32_t visible, bool unused);
void TextScript_SkipToken_0053F310();
float Map_ScaleLength_0054CC10(float length, float scale);
void Map_DrawNoiseRing_0054CC70(const Vec2* position, float radius, int32_t alpha, float scale);
bool Map_CompareBlips_0054CEB0(const MapBlip* self, const MapBlip* other);
void Map_AddNoise_0054CFF0(const Vec2* position, float maxRadius, float scale);
void Map_BlipMed3_0054E0B0(MapBlip* first, MapBlip* middle, MapBlip* last);
void WeaponSwapperLayout_t_SetPosition_005506B0(InvStatusLayout_t* self, const float* rect);
void WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(InvStatusLayout_t* self, const float* rect, word_t index);
void InvStatusLayout_t_SetAmmoTextRect_00550700(InvStatusLayout_t* self, const float* rect);
void InvStatusLayout_t_SetAmmoSpacing_00550720(InvStatusLayout_t* self, float spacing);
const wchar16* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
void Matrix_SetTranslate_0057E480(Matrix* self, const Vec4* position);
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle);
void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
int32_t IsNoTextMarker_00589FA0(const wchar16* text);
void FreeAim_t_DrawTrail_00592740(FreeAim_t* self);
void FreeAim_t_Process_00593AE0(FreeAim_t* self);
bool CPlayer_IsFreeAiming_00599290(CPlayer* self);
void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t a3, int32_t a4);
void* Clump_t_Clone_005BC110(Clump_t* self);
ModelEntry_t* ModelList_t_FindByName_005BC2B0(ModelList_t* self, const char* name);
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
BookendModels* GetBookendModels_005FDA30();
void CIm_t_SetRotation_00608960(float degrees);
void SetRenderState_0060BFC0(int32_t state, word_t value);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
float Vec3_Length_0060DA40(const void* v);

// Sizes of the map blips, from the settings file.
extern float g_ExecutionAreaBlipSize_006A4E9C;
extern float g_HunterBlipSize_006A4F1C;
extern float g_DeadBlipSize_006A541C;
extern float g_AboveBelowBlipSize_006A5678;
extern float g_PlayerBlipSize_006A567C;
extern float g_LocationBlipSize_006A5680;
extern float g_PickupBlipSize_006A5684;

extern const Vec3 g_AxisY_006B3228;
extern FixedPool_t g_AnimAssociationPool_006EB448;
extern int32_t g_LevelNumber_006ECBA0;
extern ModelList_t g_ModelList_006ECE38;
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern float g_FrameTime_006ECE68;
extern uint32_t g_GameTimeMs_006ECE6C;

extern char g_ScriptToken_0075A448[];
extern const char* g_ScriptCursor_0075B0E0;
extern float g_CrosshairX_0075B11C;
extern float g_CrosshairY_0075B120;
extern float g_CrosshairDepth_0075B124;
extern void* g_MapDeadTexture_0075BF4C;
extern void* g_MapHunterTexture_0075BF54;
extern void* g_MapAboveBelowTexture_0075BF5C;

extern char g_GoalKeys_0075C7F0[kNumGoals][kGoalKeySize];
extern const wchar16* g_GoalTexts_0075C850[kNumGoals];

// Where the radar is on the screen, and what it shows.
extern float g_RadarCentreX_0075CFFC;
extern float g_RadarCentreY_0075D000;
extern float g_RadarWidth_0075D004;
extern float g_RadarHeight_0075D008;
extern float g_RadarMapWidth_0075D00C;  // the part of the map shown
extern float g_RadarMapHeight_0075D010;
extern float g_RadarRotation_0075D014;  // degrees
extern float g_NoiseAreaX_0075D06C;     // centre
extern float g_NoiseAreaY_0075D070;
extern float g_NoiseAreaWidth_0075D074;
extern float g_NoiseAreaHeight_0075D078;
extern RadarIcon_t** g_RadarIconsFirst_0075D080;  // the vector 0075D07C
extern RadarIcon_t** g_RadarIconsLast_0075D084;

extern int32_t g_NoiseActive_0075D090[kNumNoises];
extern Vec2 g_NoisePositions_0075D0D0[kNumNoises];
extern float g_NoiseScales_0075D150[kNumNoises];
extern float g_NoiseMaxRadii_0075D190[kNumNoises];
extern float g_NoiseRadii_0075D1D0[kNumNoises];
extern float g_NoiseGrowth_0075D210[kNumNoises];
extern int32_t g_NoiseAlphas_0075D250[kNumNoises];
extern MapNode g_MapNodes_0075D294[kNumMapNodes];

extern InvStatusLayout_t* g_InvStatusLayout_0075F050;
extern CText g_LevelText_0075FC88;
extern FreeAim_t g_FreeAim_0076DE50;
extern CPlayer* g_Player_00789490;
extern int32_t g_Paused_0078949C;

extern String_t g_BookendExecutionNamesA_007976D8[2];  // animations
extern String_t g_BookendExecutionNamesB_007976E8[2];  // models
extern Vec4 g_BookendExecutionVectors_007976F8[2];

extern uint8_t g_0079D0E4;  // (?) set while rotated or free sprites are drawn
extern float g_ImDepth2D_0079D0EC;
}
// @abi 0x00401040 st0()
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041CC06 void(ecx)
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
// @abi 0x004226E0 st0(s0)
// @abi 0x0042D516 void(ecx,s0:b)
// @abi 0x00432931 eax(s0,s1,s2:b)
// @abi 0x004349B8 void(s0)
// @abi 0x004A3F90 eax(s0)
// @abi 0x004AA890 eax(ecx,s0,s1)
// @abi 0x004AAB80 void(ecx,s0)
// @abi 0x004AB7B0 eax(ecx,s0,s1:w,s2,s3)
// @abi 0x004AC860 void(ecx,s0,s1,s2)
// @abi 0x004CD580 void(ecx)
// @abi 0x004E1150 void()
// @abi 0x004E36D0 void(s0,s1,s2)
// @abi 0x004F89A0 eax(ecx)
// @abi 0x004F8A20 eax(ecx)
// @abi 0x0053E040 void(s0,s1:b)
// @abi 0x0053F310 void()
// @abi 0x0054CC10 st0(s0,s1)
// @abi 0x0054CC70 void(s0,s1,s2,s3)
// @abi 0x0054CEB0 al(ecx,s0)
// @abi 0x0054CFF0 void(s0,s1,s2)
// @abi 0x0054E0B0 void(s0,s1,s2)
// @abi 0x005506B0 void(ecx,s0)
// @abi 0x005506D0 void(ecx,s0,s1)
// @abi 0x00550700 void(ecx,s0)
// @abi 0x00550720 void(ecx,s0)
// @abi 0x0056B730 eax(ecx,s0,s1)
// @abi 0x0057E480 void(ecx,s0)
// @abi 0x0057F6A0 void(ecx,s0,s1)
// @abi 0x00580ED0 eax(s0)
// @abi 0x00580EF0 void(s0)
// @abi 0x005811B0 eax(ecx,s0)
// @abi 0x00589FA0 eax(s0)
// @abi 0x00592740 void(ecx)
// @abi 0x00593AE0 void(ecx)
// @abi 0x00599290 al(ecx)
// @abi 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
// @abi 0x005BC110 eax(ecx)
// @abi 0x005BC2B0 eax(ecx,s0)
// @abi 0x005C0820 void(ecx)
// @abi 0x005C0880 void(ecx)
// @abi 0x005FDA30 eax()
// @abi 0x00608960 void(s0)
// @abi 0x0060BFC0 void(s0,s1)
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060DA40 st0(s0)

static void CopyFloats4(float* out, const float* in)
{
    for (int32_t i = 0; i < 4; i++) {
        out[i] = in[i];
    }
}

static void CopyString(char* out, const char* text)
{
    char c;
    do {
        c = *text++;
        *out++ = c;
    } while (c != '\0');
}

// ---- Execution bookends -------------------------------------------------------------------------

// Creates the bookend models that are still missing and starts their animations, then animates and
// draws the first one.
// @fn 0x0053E4B0 void()
extern "C" void BookendModels_Render_0053E4B0()
{
    BookendModels* self = GetBookendModels_005FDA30();

    SetRenderState_0060BFC0(6, 1);
    SetRenderState_0060BFC0(8, 1);

    for (int32_t i = 0; i < 2; i++) {
        if (self->clumps[i] != nullptr) {
            continue;
        }
        ModelEntry_t* model = ModelList_t_FindByName_005BC2B0(&g_ModelList_006ECE38, g_BookendExecutionNamesB_007976E8[i].text);
        if (model == nullptr) {
            continue;
        }
        Clump_t* clump = (Clump_t*)Clump_t_Clone_005BC110(model->clump);
        self->clumps[i] = clump;
        BuildSkinBoneBoxes_004E36D0(nullptr, clump, nullptr);
        if (FindAnimGroup_004A3F90("Bookends") == nullptr) {
            continue;
        }
        void* hierarchy = FindHierarchy_00432931(g_BookendExecutionNamesA_007976D8[i].text, "Bookends", false);
        if (hierarchy == nullptr) {
            continue;
        }
        CAnimBlendClumpData_t_UnlinkAll_004CD580(self->clumps[i]->extraData);
        CAnimBlendAssociation* anim =
            (CAnimBlendAssociation*)FixedPool_t_Alloc_005811B0(&g_AnimAssociationPool_006EB448, 0x40);
        if (anim != nullptr) {
            anim = CAnimBlendAssociation_CAnimBlendAssociation_004AA890(anim, self->clumps[i], hierarchy);
        }
        self->anims[i] = anim;
        CAnimBlendClumpData_t_AddAssociation_004AB7B0(self->clumps[i]->extraData, anim, 4, 0.0f, 1.0f);
        self->anims[i]->flags |= kAnimFlagLinked;
        CAnimBlendAssociation_Start_004AAB80(self->anims[i], 0.0f);
    }

    if (self->clumps[0] == nullptr) {
        return;
    }
    Frame_t* frame = self->clumps[0]->rootFrame;
    Matrix_SetTranslate_0057E480(&frame->local, &g_BookendExecutionVectors_007976F8[0]);
    Matrix_Rotate_0057F6A0(&frame->local, &g_AxisY_006B3228, 90.0f);
    Frame_t_MarkDirty_005C0820(frame);
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    float timeStep = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    CAnimBlendClumpData_t_UpdateAnims_004AC860(self->clumps[0]->extraData, self->clumps[0]->hierarchy, timeStep, 1);
    Hierarchy_t_UpdateMatrices_0041CC06(self->clumps[0]->hierarchy);
    Clump_t_RenderLit_005BBD50(self->clumps[0], 0xFF, 0, 0, 0);
}

// ---- Inventory layout file ----------------------------------------------------------------------

static void ReadToken()
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", g_ScriptToken_0075A448);
    TextScript_SkipToken_0053F310();
}

static bool TokenIs(const char* word)
{
    return strcmp(g_ScriptToken_0075A448, word) == 0;
}

// Reads STATUS.txt, the layout of the inventory display, into a new layout object.
// @fn 0x00559B00 void()
extern "C" void InvStatusLayout_t_OnToken_00559B00()
{
    Mem_Free_00580EF0(g_InvStatusLayout_0075F050);
    InvStatusLayout_t* layout = (InvStatusLayout_t*)Mem_Alloc_00580ED0(sizeof(InvStatusLayout_t));
    if (layout != nullptr) {
        memset(layout, 0, sizeof(InvStatusLayout_t));
    }
    g_InvStatusLayout_0075F050 = layout;

    float rect[4];
    for (ReadToken(); !TokenIs("<END>"); ReadToken()) {
        if (TokenIs("POSITIONING")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetPosition_005506B0(g_InvStatusLayout_0075F050, rect);
        }
        if (TokenIs("LG_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(g_InvStatusLayout_0075F050, rect, 0);
        } else if (TokenIs("SM_WEAPON")) {
            ParseRect_004349B8(rect);
            WeaponSwapperLayout_t_SetCurrentWeaponRect_005506D0(g_InvStatusLayout_0075F050, rect, 1);
        } else if (TokenIs("AMMO_TEXT")) {
            ParseRect_004349B8(rect);
            InvStatusLayout_t_SetAmmoTextRect_00550700(g_InvStatusLayout_0075F050, rect);
        } else if (TokenIs("AMMO_SPACING")) {
            float spacing;
            sscanf(g_ScriptCursor_0075B0E0, "%f", &spacing);
            TextScript_SkipToken_0053F310();
            InvStatusLayout_t_SetAmmoSpacing_00550720(g_InvStatusLayout_0075F050, spacing);
        }
    }
}

// ---- Crosshair ----------------------------------------------------------------------------------

// Blends the player's transparency to its new value in a quarter of a second. This is the body of
// 00592650, which the original reaches with a tail jump.
static void UpdatePlayerFade(FreeAim_t* aim)
{
    if (!aim->playerFading) {
        return;
    }
    CPlayer* player = g_Player_00789490;
    float now = (float)(g_GameTimeMs_006ECE6C / 1000.0);
    float elapsed = (float)((double)now - aim->playerFadeStart);
    if (elapsed < 0.25f && elapsed >= 0.0f) {
        int32_t from = aim->playerFadeFrom;
        int32_t change = aim->playerFadeTo - from;
        AT(int32_t, player, 0xF4) = 4;  // (?) kind of fade
        float alpha = (float)((double)elapsed * change * 4.0 + from);
        player->fadeAlpha = (uint8_t)(int32_t)alpha;
    } else {
        AT(int32_t, player, 0xF4) = 4;
        player->fadeAlpha = aim->playerFadeTo;
        aim->playerFading = false;
    }
}

// Shows the crosshair and runs free aiming while the living player holds a gun or something to throw.
// @fn 0x0053F700 void()
extern "C" void UpdateCrosshair_0053F700()
{
    CPlayer* player = g_Player_00789490;
    if ((CPed_HasFirearm_004F89A0(player) != 0 || CPed_IsHoldingThrowable_004F8A20(player) != 0)
        && (!player->qteActive || player->qteTimeLeft > 0.0f)
        && (player->playerFlags & kPlayerFlagNoCrosshair) == 0
        && player->health > 0.0f
        && AT(int32_t, player, 0x560) == 0) {
        SetCrosshairVisible_0053E040(1, false);
        FreeAim_t_Process_00593AE0(&g_FreeAim_0076DE50);
    } else {
        SetCrosshairVisible_0053E040(0, false);
        FreeAim_t_SetPlayerFaded_0042D516(&g_FreeAim_0076DE50, 0);
    }
    UpdatePlayerFade(&g_FreeAim_0076DE50);
}

// Draws the parts of the crosshair, turned around its centre. The sprites are upside down: they
// start at the bottom and have a negative height.
// @fn 0x0053F7A0 void()
extern "C" void DrawCrosshair_0053F7A0()
{
    FreeAim_t* aim = &g_FreeAim_0076DE50;

    g_0079D0E4 = 1;
    CIm_t_SetRotation_00608960(aim->rotation);
    g_ImDepth2D_0079D0EC = g_CrosshairDepth_0075B124;

    for (uint32_t i = 0; i < (uint32_t)aim->reticleCount; i++) {
        int32_t colour = aim->reticleColour[i];  // one grey level, also used as alpha
        float size = (float)(aim->reticleScale[i] * (double)0.05f);
        double halfSize = size * 0.5;
        float left = (float)(g_CrosshairX_0075B11C - halfSize);
        float bottom = (float)(g_CrosshairY_0075B120 + halfSize);
        float right = (float)(g_CrosshairX_0075B11C + halfSize);
        float top = (float)(g_CrosshairY_0075B120 - halfSize);
        CPlayer* player = g_Player_00789490;
        if (player != nullptr && CPlayer_IsFreeAiming_00599290(player)) {
            CIm_t_DrawSprite_0042041B(left, bottom, right - left, top - bottom, colour, colour, colour, colour,
                                      aim->reticleTextures[aim->reticleType[i]], false, 0, 0);
        }
    }

    g_ImDepth2D_0079D0EC = 0.0f;
    g_0079D0E4 = 0;
    FreeAim_t_DrawTrail_00592740(aim);
    NullStub_004E1150();
    CIm_t_SetRotation_00608960(0.0f);
}

// ---- Goals --------------------------------------------------------------------------------------

static void MoveGoal(int32_t to, int32_t from)
{
    CopyString(g_GoalKeys_0075C7F0[to], g_GoalKeys_0075C7F0[from]);
    g_GoalTexts_0075C850[to] = g_GoalTexts_0075C850[from];
    g_GoalKeys_0075C7F0[from][0] = '\0';
    g_GoalTexts_0075C850[from] = nullptr;
}

// Takes the goal out of a slot. Mode 0 puts it in front of all others, mode 1 drops it and moves the
// goals behind it up. Mode 0 shifts all slots, not just those before this one, so a goal in the last
// slot would be lost.
// @fn 0x00547A00 void(s0,s1)
extern "C" void Goals_ShiftSlots_00547A00(int32_t mode, int32_t slot)
{
    char key[kGoalKeySize];
    CopyString(key, g_GoalKeys_0075C7F0[slot]);
    const wchar16* text = g_GoalTexts_0075C850[slot];
    g_GoalKeys_0075C7F0[slot][0] = '\0';
    g_GoalTexts_0075C850[slot] = nullptr;

    if (mode == kGoalsInsertFront) {
        for (int32_t i = kNumGoals - 2; i >= 0; i--) {
            MoveGoal(i + 1, i);
        }
        CopyString(g_GoalKeys_0075C7F0[0], key);
        g_GoalTexts_0075C850[0] = text;
    } else if (mode == kGoalsCloseGap) {
        for (int32_t i = slot; i < kNumGoals - 1; i++) {
            MoveGoal(i, i + 1);
        }
    }
}

// Adds a goal at the front of the list. Returns 0 if it is already there or the list is full.
// A goal without a text is ignored, which counts as success.
// @fn 0x00548FE0 eax(s0)
extern "C" int32_t Goals_Add_00548FE0(const char* key)
{
    int32_t duration;
    if (IsNoTextMarker_00589FA0(CText_GetText_0056B730(&g_LevelText_0075FC88, key, &duration)) != 0) {
        return 1;
    }
    for (int32_t i = 0; i < kNumGoals; i++) {
        if (strcmp(g_GoalKeys_0075C7F0[i], key) == 0) {
            return 0;
        }
    }

    int32_t slot = 0;
    while (g_GoalKeys_0075C7F0[slot][0] != '\0') {
        slot++;
        if (slot >= kNumGoals) {
            return 0;
        }
    }
    CopyString(g_GoalKeys_0075C7F0[slot], key);
    if (key != nullptr) {
        g_GoalTexts_0075C850[slot] = CText_GetText_0056B730(&g_LevelText_0075FC88, key, nullptr);
    }
    Goals_ShiftSlots_00547A00(kGoalsInsertFront, slot);
    return 1;
}

// ---- Map ----------------------------------------------------------------------------------------

// Sets the size of one kind of map blip. False if the name holds no known kind.
// @fn 0x0054C8E0 al(s0,s1)
extern "C" bool Map_SetBlipSize_0054C8E0(const char* name, float size)
{
    if (strstr(name, "EXECUTION_AREA") != nullptr) {
        g_ExecutionAreaBlipSize_006A4E9C = size;
        return true;
    }
    if (strstr(name, "HUNTER") != nullptr) {
        g_HunterBlipSize_006A4F1C = size;
        return true;
    }
    if (strstr(name, "DEAD") != nullptr) {
        g_DeadBlipSize_006A541C = size;
        return true;
    }
    if (strstr(name, "ABOVEBELOW") != nullptr) {
        g_AboveBelowBlipSize_006A5678 = size;
        return true;
    }
    if (strstr(name, "PLAYER") != nullptr) {
        g_PlayerBlipSize_006A567C = size;
        return true;
    }
    if (strstr(name, "LOCATION") != nullptr) {
        g_LocationBlipSize_006A5680 = size;
        return true;
    }
    if (strstr(name, "PICKUP") != nullptr) {
        g_PickupBlipSize_006A5684 = size;
        return true;
    }
    return false;
}

// A world position as a position on the level's map, 0 to 1. The table holds the
// z values of the rectangle with the opposite sign.
// @fn 0x0054CAB0 eax(s0,s1,s2)
extern "C" Vec2* Map_WorldToMap_0054CAB0(Vec2* out, float x, float z)
{
    const double kPixelsToUnit = 0.001953125;  // 1/512

    out->x = 0.0f;
    out->y = 0.0f;
    const MapNode* node = &g_MapNodes_0075D294[g_LevelNumber_006ECBA0];
    float worldX1 = node->worldX1;
    float worldY1 = -node->worldZ1;
    float worldX2 = node->worldX2;
    float worldY2 = -node->worldZ2;
    float mapX1 = node->mapX1;
    float mapY1 = node->mapY1;
    float mapX2 = node->mapX2;
    float mapY2 = node->mapY2;

    float worldWidth = (float)fabs((float)((double)worldX2 - worldX1));
    float worldHeight = (float)fabs((float)((double)worldY2 - worldY1));
    float mapWidth = (float)fabs((float)((double)mapX2 - mapX1));
    float mapHeight = (float)fabs((float)((double)mapY2 - mapY1));

    float offsetX = (float)(((double)x - worldX1) * mapWidth / worldWidth * kPixelsToUnit);
    out->x = (float)(mapX1 * kPixelsToUnit + offsetX);
    float offsetY = (float)(((double)z - worldY1) * mapHeight / worldHeight * kPixelsToUnit);
    out->y = (float)(mapY1 * kPixelsToUnit + offsetY);
    return out;
}

// Grows the noise rings, fades those that have their full size, and draws the ones on the radar.
// @fn 0x0054D070 void()
extern "C" void Map_UpdateNoises_0054D070()
{
    float frames = 0.0f;  // since the last update, in steps of 30 ms
    if (g_Paused_0078949C == 0) {
        uint32_t elapsedMs = g_FrameDeltaMs_006ECE5C;
        if (elapsedMs == 0) {
            elapsedMs = 1;
        }
        frames = (float)(elapsedMs / 30.0);
    }

    for (int32_t i = 0; i < kNumNoises; i++) {
        if (g_NoiseActive_0075D090[i] == 0) {
            continue;
        }
        g_NoiseRadii_0075D1D0[i] = (float)((double)g_NoiseGrowth_0075D210[i] * frames + g_NoiseRadii_0075D1D0[i]);
        if (g_NoiseMaxRadii_0075D190[i] <= g_NoiseRadii_0075D1D0[i]) {
            g_NoiseRadii_0075D1D0[i] = g_NoiseMaxRadii_0075D190[i];
        }
        if (g_NoiseMaxRadii_0075D190[i] == g_NoiseRadii_0075D1D0[i]) {
            g_NoiseAlphas_0075D250[i] += (int32_t)(frames * -20.0);
            if (g_NoiseAlphas_0075D250[i] < 0) {
                g_NoiseAlphas_0075D250[i] = 0;
                g_NoiseActive_0075D090[i] = 0;
                continue;
            }
        }

        const Vec2* position = &g_NoisePositions_0075D0D0[i];
        float diameter = g_NoiseRadii_0075D1D0[i] + g_NoiseRadii_0075D1D0[i];
        float size = Map_ScaleLength_0054CC10(diameter, g_NoiseScales_0075D150[i]);
        float distanceX = g_NoiseAreaX_0075D06C - position->x;
        float distanceY = g_NoiseAreaY_0075D070 - position->y;
        float limitX = (float)(g_NoiseAreaWidth_0075D074 * 0.5 + size * 0.5);
        float limitY = (float)(g_NoiseAreaHeight_0075D078 * 0.5 + size * 0.5);
        // The original only looks at the left and upper side: there is no fabs here.
        if (!(limitX < distanceX) && !(limitY < distanceY)) {
            Map_DrawNoiseRing_0054CC70(position, g_NoiseRadii_0075D1D0[i], g_NoiseAlphas_0075D250[i],
                                       g_NoiseScales_0075D150[i]);
        }
    }
}

// Angle between a direction and the z axis, 0 to 360 degrees; directions with a negative x are in
// the second half.
// @fn 0x0054D5A0 st0(s0,s1,s2)
extern "C" float DirectionToDegrees_0054D5A0(float x, float y, float z)
{
    const double kRadiansToDegrees = 57.295780181884766;  // as a float

    float cosine = (float)(x * 0.0 + y * 0.0 + z);
    if (cosine > 1.0f) {
        cosine = 1.0f;
    } else if (cosine < -1.0f) {
        cosine = -1.0f;
    }
    if (x >= 0.0f) {
        return (float)(ACos_004226E0(cosine) * kRadiansToDegrees);
    }
    if (x < 0.0f) {
        return (float)(360.0 - ACos_004226E0(cosine) * kRadiansToDegrees);
    }
    return 0.0f;
}

// Draws a hunter on the map: a cross for a dead one, an arrow in his direction for one on the
// player's level, or a sign that he is above or below. rgba holds four bytes, red first.
// @fn 0x0054D660 void(s0,s1,s2,s3,s4:b,s5,s6,s7)
extern "C" void Map_DrawArrowBlip_0054D660(int32_t mapFixed, int32_t heightRelation, const Vec2* position,
                                           const Vec3* direction, bool dead, float scale, float mapRotation, uint32_t rgba)
{
    uint8_t red = (uint8_t)rgba;
    uint8_t green = (uint8_t)(rgba >> 8);
    uint8_t blue = (uint8_t)(rgba >> 16);
    uint8_t alpha = (uint8_t)(rgba >> 24);

    float angle = DirectionToDegrees_0054D5A0(direction->x, 0.0f, -direction->z);
    if (mapFixed == 0) {
        angle = (float)(mapRotation + 180.0 + angle);
    }

    if (dead) {
        if (heightRelation == kSameLevel) {
            float size = Map_ScaleLength_0054CC10(g_DeadBlipSize_006A541C, scale);
            double halfSize = size * 0.5;
            CIm_t_DrawSprite_0042041B((float)(position->x - halfSize), (float)(position->y - halfSize), size, size,
                                      red, green, blue, alpha, g_MapDeadTexture_0075BF4C, true, 0, 0);
        }
        return;
    }

    float size = 1.0f;
    void* texture = nullptr;
    if (heightRelation == kSameLevel) {
        texture = g_MapHunterTexture_0075BF54;
        CIm_t_SetRotation_00608960(angle);
        size = (float)(Map_ScaleLength_0054CC10(g_HunterBlipSize_006A4F1C, scale) * 0.65);
    } else if (heightRelation == kPlayerBelow || heightRelation == kPlayerAbove) {
        texture = g_MapAboveBelowTexture_0075BF5C;
        float rotation;
        if (heightRelation == kPlayerBelow) {
            if (alpha > 0xA0) {
                alpha = 0xA0;
            }
            rotation = 0.0f;
        } else {
            alpha >>= 1;
            rotation = 180.0f;
        }
        CIm_t_SetRotation_00608960(rotation);
        size = (float)(Map_ScaleLength_0054CC10(g_AboveBelowBlipSize_006A5678, scale) * 0.65);
    }

    g_0079D0E4 = 1;
    double halfSize = size * 0.5;
    CIm_t_DrawSprite_0042041B((float)(position->x - halfSize), (float)(position->y - halfSize), size, size,
                              red, green, blue, alpha, texture, false, 0, 0);
    g_0079D0E4 = 0;
}

// Starts a noise ring for a noise at a world position. A noise outside the radar is shown at its edge.
// @fn 0x0054D9B0 void(s0,s1)
extern "C" void Map_AddNoiseAt_0054D9B0(const Vec3* position, float radius)
{
    const double kDegreesToRadians = 0.01745299994945526;  // 0.017453 as a float

    const Vec3* playerPosition = (const Vec3*)(AT(uint8_t*, g_Player_00789490->clump, 0) + 0x70);
    Vec2 playerOnMap;
    Vec2 noiseOnMap;
    Map_WorldToMap_0054CAB0(&playerOnMap, playerPosition->x, playerPosition->z);
    Map_WorldToMap_0054CAB0(&noiseOnMap, position->x, position->z);

    Vec2 offset;
    offset.x = noiseOnMap.x - playerOnMap.x;
    offset.y = noiseOnMap.y - playerOnMap.y;
    Vec2 direction = offset;
    float distance = (float)sqrt((float)((double)offset.x * offset.x + (double)offset.y * offset.y));
    if (offset.x != 0.0f || offset.y != 0.0f) {
        direction.x = offset.x / distance;
        direction.y = offset.y / distance;
    }
    float edge = (float)(g_RadarMapWidth_0075D00C * 0.5);
    if (edge <= distance) {
        distance = edge;
    }

    double degrees = DirectionToDegrees_0054D5A0(direction.x, 0.0f, -direction.y);
    float angle = (float)((degrees + g_RadarRotation_0075D014 + 90.0) * kDegreesToRadians);
    float cosine = (float)cos(angle);
    float x = cosine * distance;
    float sine = (float)sin(angle);
    float y = sine * distance;
    x = (float)((double)g_RadarWidth_0075D004 * x / g_RadarMapWidth_0075D00C);
    y = (float)((double)g_RadarHeight_0075D008 * y / g_RadarMapHeight_0075D010);

    Vec2 onRadar;
    onRadar.x = g_RadarCentreX_0075CFFC + x;
    onRadar.y = g_RadarCentreY_0075D000 + y;
    Map_AddNoise_0054CFF0(&onRadar, radius, g_RadarHeight_0075D008 / g_RadarMapHeight_0075D010);
}

// ---- Script map icons ---------------------------------------------------------------------------

// Makes a white icon that stands still at the origin, with its own copy of the name.
// @fn 0x0054DBA0 eax(ecx,s0)
extern "C" RadarIcon_t* RadarIcon_t_Ctor_0054DBA0(RadarIcon_t* self, const char* name)
{
    for (int32_t i = 0; i < 4; i++) {
        self->position[i] = 0.0f;
        self->direction[i] = 0.0f;
        self->target[i] = 0.0f;
        self->wanderCentre[i] = 0.0f;
        self->patrolA[i] = 0.0f;
        self->patrolB[i] = 0.0f;
    }
    self->mode = kIconStill;
    self->timeLeft = 0;
    self->wanderRadius = 0.0f;
    self->wanderSpeed = 0.0f;
    self->patrolParam = 0.0f;
    self->patrolSpeed = 0.0f;

    self->name = (char*)Mem_Alloc_00580ED0((uint32_t)strlen(name) + 1);
    CopyString(self->name, name);
    self->colour = 0xFFFFFFFF;
    return self;
}

// The script map icon with this name, or null.
// @fn 0x0054DE80 eax(s0)
extern "C" RadarIcon_t* RadarIcon_Find_0054DE80(const char* name)
{
    RadarIcon_t** icons = g_RadarIconsFirst_0075D080;
    if (icons == nullptr) {
        return nullptr;
    }
    uint32_t count = (uint32_t)(g_RadarIconsLast_0075D084 - icons);
    for (uint32_t i = 0; i < count; i++) {
        if (strcmp(icons[i]->name, name) == 0) {
            return icons[i];
        }
    }
    return nullptr;
}

// Distance from the icon to a point.
static float DistanceTo(const RadarIcon_t* self, const float* point)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, self->position, point);
    return Vec3_Length_0060DA40(&offset);
}

// Sends a wandering icon to a random point in its circle, at least a fifth of the radius away.
// @fn 0x0054F120 void(ecx)
extern "C" void RadarIcon_t_PickWanderTarget_0054F120(RadarIcon_t* self)
{
    const double kTwoPi = 6.2831854820251465;  // as a float

    Vec4 target;
    float distance;
    do {
        float angle = (float)(RandomFloat_00401040() * kTwoPi + 0.0);
        float maxRadius = self->wanderRadius;
        float radius = (float)((double)RandomFloat_00401040() * maxRadius + 0.0);  // a range that starts at 0
        float sine = (float)sin(angle);
        float cosine = (float)cos(angle);
        Vec4 offset = {cosine * radius, 0.0f, sine * radius, 0.0f};
        target = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&target, self->wanderCentre, &offset);
        distance = DistanceTo(self, &target.x);
    } while (!(self->wanderRadius * (double)0.2f < distance));

    distance = DistanceTo(self, &target.x);
    CopyFloats4(self->target, &target.x);
    self->timeLeft = (int32_t)((double)distance / self->wanderSpeed * 1000.0);
}

// Sends a patrolling icon to the end of its path that is farther away.
// @fn 0x0054F2E0 void(ecx)
extern "C" void RadarIcon_t_PickPatrolTarget_0054F2E0(RadarIcon_t* self)
{
    float distanceA = DistanceTo(self, self->patrolA);
    float distanceB = DistanceTo(self, self->patrolB);
    CopyFloats4(self->target, distanceB > distanceA ? self->patrolB : self->patrolA);
    float distance = DistanceTo(self, self->target);
    self->timeLeft = (int32_t)((double)distance / self->patrolSpeed * 1000.0);
}

// Moves the icon toward its target. When it arrives it stops, or picks the next target.
// @fn 0x0054F4C0 void(ecx,s0)
extern "C" void RadarIcon_t_Update_0054F4C0(RadarIcon_t* self, int32_t elapsedMs)
{
    if (self->mode == kIconStill) {
        return;
    }
    self->timeLeft -= elapsedMs;
    if (self->timeLeft <= 0) {
        CopyFloats4(self->position, self->target);
        if (self->mode == kIconWander) {
            RadarIcon_t_PickWanderTarget_0054F120(self);
        } else if (self->mode == kIconPatrol) {
            RadarIcon_t_PickPatrolTarget_0054F2E0(self);
        } else {
            self->mode = kIconStill;
        }
        return;
    }

    Vec4 way = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&way, self->target, self->position);
    CopyFloats4(self->direction, &way.x);
    if (Vec3IsZero_0041A300((const Vec3*)self->direction) == 0) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(self->direction));
        Vec3_Scale_0060D860(self->direction, self->direction, scale);
    }
    float part = (float)((double)elapsedMs / (self->timeLeft + elapsedMs));
    Vec4 step = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&step, &way, part);
    Vec3_Add_0060D800(self->position, self->position, &step);
}

// ---- Sorting the blips (std::sort) --------------------------------------------------------------

// Puts a good pivot in the middle: the median of three, or of nine for more than 40 blips.
// last is the last blip itself, not the end.
// @fn 0x0054F3E0 void(s0,s1,s2)
extern "C" void Map_BlipMedian_0054F3E0(MapBlip* first, MapBlip* middle, MapBlip* last)
{
    int32_t count = (int32_t)(last - first);
    if (count > 40) {
        int32_t step = (count + 1) / 8;
        Map_BlipMed3_0054E0B0(first, first + step, first + 2 * step);
        Map_BlipMed3_0054E0B0(middle - step, middle, middle + step);
        Map_BlipMed3_0054E0B0(last - 2 * step, last - step, last);
        Map_BlipMed3_0054E0B0(first + step, middle, last - step);
    } else {
        Map_BlipMed3_0054E0B0(first, middle, last);
    }
}

// @fn 0x0054F880 void(s0,s1)
extern "C" void Map_BlipInsertionSort_0054F880(MapBlip* first, MapBlip* last)
{
    if (first == last) {
        return;
    }
    for (MapBlip* next = first + 1; next != last; next++) {
        MapBlip value = *next;
        MapBlip* hole = next;
        if (Map_CompareBlips_0054CEB0(&value, first)) {
            // Goes before all others: move the whole sorted part up.
            for (; hole != first; hole--) {
                *hole = hole[-1];
            }
        } else {
            for (; Map_CompareBlips_0054CEB0(&value, hole - 1); hole--) {
                *hole = hole[-1];
            }
        }
        *hole = value;
    }
}
