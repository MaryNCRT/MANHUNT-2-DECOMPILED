// The table of level names in menu order, the visibility of the mirror, loading a level, and the
// [CAM_SETTINGS] block of a level's settings file.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AISystem_t.h"
#include "mh2/classes/AmbientStreamManager_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/CutsceneCamera_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FadedEntityRenderer_t.h"
#include "mh2/classes/FlagSet20_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/LoadingBar_t.h"
#include "mh2/classes/LureTrajectory_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/PlayerCamera_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/SavedSlot_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cMusicManager.h"
#include "mh2/classes/cSampleManager.h"
#include "mh2/classes/cSpeechManager.h"

// MSVC std::vector.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

static const int32_t kNumLevelNames = 128;
struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

static const float kFloatMax = 3.4028234663852886e+38f;
static const int32_t kNotFound = -1;
static const int32_t kGameStatePlaying = 1;
static const int32_t kLevelOutcomeNone = 5;  // (?) set when a level starts
static const uint32_t kPlayerFlag8000000 = 0x8000000;

// In SaveProfile_t
static const uint32_t kSavedInventoryOffset = 0x55D08;
static const uint32_t kHasLevelStatsOffset = 0x5827C;

enum ColourRampLevel {
    RAMP_BASE = 1,
    RAMP_3 = 3,
    RAMP_BOOKEND = 4,
};

// Rows of PlayerCamera_t::shakeParams
enum CameraShake {
    SHAKE_STAND,
    SHAKE_SNEAK_WALK,
    SHAKE_SNEAK_RUN,
    SHAKE_SPRINT,
    SHAKE_CRAWL,
    SHAKE_EXECUTION,
    SHAKE_SCRIPTED_DEFAULT,
    SHAKE_SCRIPTED,  // starts as a copy of the default
};

extern "C" {
// Level list
extern LevelName g_LevelNames_006EBF90[kNumLevelNames];
extern int32_t g_NumLevels_006EC99C;
extern int32_t g_LevelNumbers_006EC9A0[kNumLevelNames];  // an intro and an outro share their level's number

// Mirror
extern CEntity* g_Mirror_00789494;  // the mirror whose reflection is drawn
extern bool g_DrawReflections_00789462;
extern float g_ScreenMinX_007894FC;  // part of the screen the mirror covers, 0 to 1
extern float g_ScreenMinY_00789500;
extern float g_ScreenMaxX_00789504;
extern float g_ScreenMaxY_00789508;
extern CSphere_t g_ViewSphere_0077D748;
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern Camera_t* g_Camera_00789488;

// Level
extern CPlayer* g_Player_00789490;
extern GameApp* g_GameApp_0079E700;
extern LevelSettings_t g_LevelSettings_00789510;
extern String_t g_LevelName_007895E4;
extern String_t g_GraphName_007595A4;
extern CText g_LevelText_0075FC88;
extern CMhGlobalData g_GlobalData_007604AC;
extern uint8_t* g_SaveProfile_007604B0;  // SaveProfile_t, the profile field of g_GlobalData
extern int32_t g_ContinueSavedLevel_0075B71C;
extern int32_t g_GameState_006D3834;  // 1 while playing
extern int32_t g_LevelOutcome_006D3830;
extern int32_t g_LevelEnded_007894AC;
extern int32_t g_LoadingStep_0075B85C;
extern int32_t g_LoadingSteps_0075B858;
extern int32_t g_IgnoreStreaming_00704FF4;
extern int32_t g_SkipWorldLoadedCheck_00706380;
extern int32_t g_HeapBytesBeforeLevel_00789454;
extern bool g_InlineColoursEnabled_006A320C;
extern uint8_t g_MemPhaseFlag_006B324C;
extern uint8_t g_SavedMemPhaseFlag_0076CEFC;
extern uint8_t g_RestoreEntityStates_0075754A;
extern int32_t g_ClockPrevTimeMs_006ECE58;
extern int32_t g_WorldLightChanged_0075B77C;
extern void* g_MarkerTarget_00758708;
extern uint8_t g_0076F4BD;
extern void* g_Unknown_00789474;  // a one-byte object, freed with the level
extern int32_t g_Unknown_0075D050;
extern float g_Unknown_006E5FC8;
extern FlagSet20_t g_LevelFlags_0078D660;
extern AISystem_t g_AISystem_0075F720;
extern LureTrajectory_t g_LureTrajectory_007970A8;
extern MaterialManager_t g_MaterialTypes_0077E918;
extern CutsceneCamera_t g_CutsceneCamera_0077E640;
extern cSampleManager g_SampleManager_006FC2E0;
extern cMusicManager g_MusicManager_006FC1B8;

// Player camera
extern PlayerCamera_t g_PlayerCamera_0076F240;
extern Vec4 g_DefaultOffset_0076F2F0;
extern Vec4 g_AimOffset_0076F300;
extern float g_FollowHeight_0076F2BC;
extern float g_CrouchCameraHeight_0076F850;
extern float g_CrouchCameraHeight_0076F854;

// Strings and memory
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
void vector_String_t_push_back_00546290(StdVector<String_t>* self, const String_t* value);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
void* Mem_Alloc_00580ED0(word_t size);
void Mem_Free_00580EF0(void* memory);
Heap_t* GetHeap_00580E30();
void* ReturnThis_0056ABD0(void* self);

// Vectors
void* Vec4Zero_00414A50(void* self);
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
void* Vec4_t_Set_00414BF0(Vec4* self, const Vec4* value);
void Vec3_TransformBy_00580410(Vec4* self, const void* v, const Matrix* matrix);
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
Vec4* VectorDivide_004AFA00(Vec4* out, const void* v, float divisor);

// Mirror
void CEntity_UpdateBoundingCentre_004E3450(CEntity* self);
int32_t Sphere_TestSphere_004D8540(const void* a, const void* b);
int32_t ViewFrustum_t_DrawPlaneQuad_0041CAB1(ViewFrustum_t* self, const void* halfExtents, const void* centre,
                                             const Matrix* matrix, int32_t* firstPlane);
int32_t WorldToScreen_005C3EE0(const Vec4* point, Vec4* screen);
int32_t GetScreenWidth_0042EC26();
word_t GetScreenHeight_005B7840();

// Loading screen
void LoadingScreen_Advance_0053E180();
void Sub_0053E1A0();
void UnloadLoadingTextures_0053E1B0();
LoadingBar_t* LoadingBar_t_GetInstance_0042E162();
void LoadingBar_t_DrawLoadingScreen_0041E6DE(LoadingBar_t* self, int32_t total, int32_t progress);

// Parts of a level
void SetCrawlEnabled_00515490(uint8_t enabled);
void Sub_0053F5A0(uint8_t a1);
int32_t GetLevelNameType_005C3200(const char* name);
void SetAnimTranslationScale_004AF880(bool coarse);
word_t SaveProfile_t_GetDifficulty_00547CC0();
void DisableCheatsInNewLevel_0056F180();
void ApplyCheatsToPlayer_0056F1B0();
void RadarIcon_RemoveAll_0040DC53();
void ClearTransparentList_005C5BD0();
void Clock_t_Start_004B1820();
void Clock_t_ResetFrameCounters_007D2A70();
int32_t CText_LoadLevelText_0056B3F0(CText* self);
void ResetHudForLevel_0053E1E0();
void Goals_Clear_00547BD0();
HudManager_t* HudManager_t_GetInstance_0041CD6C();
void HudManager_t_Reset_0055A320(HudManager_t* self);
// @abi 0x004E1150 void()
void NullStub_004E1150();
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
void EntityShadowManager_InitLevel_005BE330(EntityShadowManager* self);
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
void CharDamage_t_Reset_005B9840(CharDamage_t* self, bool clearPlayer);
// @abi 0x004202E6 eax()
int32_t AlwaysTrue_004202E6();
void cSampleManager_LoadLevelBanks_007D6040(cSampleManager* self);
cSpeechManager* cSpeechManager_GetInstance_004CB2A0();
void cSpeechManager_LoadLevel_004CCFC0(cSpeechManager* self);
void cMusicManager_LoadLevelStreams_004C7EE0(cMusicManager* self);
AmbientStreamManager_t* AmbientStreamManager_t_GetInstance_007D2B60();
void AmbientStreamManager_t_LoadLevelConfig_004B2140(AmbientStreamManager_t* self);
void cDMAudio_SetMusicMode_004C58A0(word_t mode);
void LevelSettings_t_Load_005C9ED0(LevelSettings_t* self);
void CColourRamp_t_PushRamp_00606B80(int32_t level, const char* textureName, int32_t slice, float fadeTime);
void CColourRamp_t_Restore_00606B60(word_t level);
int32_t LoadAnimFile_007D2450();
void MaterialManager_t_LoadMatBin_005BC820(MaterialManager_t* self);
int32_t CreateWorld_005C3D00();
World_t* GetWorld_005C31C0(bool mainWorld);
void CWeaponManager_t_Init_00605A70();
bool CutsceneCamera_t_Load_00583E90(CutsceneCamera_t* self);
int32_t LoadLevelScripts_005DEEC0();
void FlagSet20_t_Clear_005D1060(FlagSet20_t* self);
int32_t LoadAllTypeData_004EC430();
void InitContactPools_004D0E10();
void Frame_t_MarkDirty_005C0820(Frame_t* self);
void CGlass_t_Init_005E1520();
void Map_Reset_0054CA50();
void CDecals_t_Init_005E4BA0();
void LureTrajectory_t_Init_005FC520(LureTrajectory_t* self);
void Inventory_Reset_0054C320();
void AISystem_t_Initialise_00569C00(AISystem_t* self);
int32_t LoadGraph_005C3250(const char* name, bool a2);
int32_t InitLevelEntities_004ECAF0(int32_t isFreshLoad);
void RestoreInventory_0056A720(SavedSlot_t* slots);
void CPlayer_SaveInventory_00598210(CPlayer* self);
void CPlayer_ClearSavedInventory_00598370();
void CPlayer_SetTargetPitch_0059D690(CPlayer* self, float pitch);
void CCoronas_t_RegisterLevelLights_005E9820();
void Graph_InitNodeLights_00417EF0();
void Graph_ApplyObjectConnections_00416D90();
void InitCutscenes_005D06E0();
FadedEntityRenderer_t* FadedEntityRenderer_t_GetInstance_00587AC0();
void FadedEntityRenderer_t_Reset_00587870(FadedEntityRenderer_t* self);
int32_t SetMessageScreen_00549490(int32_t screen);
void ResetAll_005B36E0();
void CMhGlobalData_RestoreLevelStats_0056BCA0(CMhGlobalData* self);
void CMhGlobalData_StoreLevelStats_0056BD90(CMhGlobalData* self);
void BspTriangleCheckInitialize_005CC340();
void ClearMouseState_004B00B0();

// Camera settings
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
void PlayerCamera_t_SetLookAtOffset_00591030(PlayerCamera_t* self, const Vec4* offset);
void PlayerCamera_t_SetPositionOffset_00590FD0(PlayerCamera_t* self, const Vec4* offset);
void PlayerCamera_t_SetThirdOffset_00591090(PlayerCamera_t* self, const Vec4* offset);
void Sub_00591120(PlayerCamera_t* self, float diveHeight);
void Sub_00591140(PlayerCamera_t* self, float defaultZoom);
void PlayerCamera_t_SetShakeParams_00591160(PlayerCamera_t* self, int32_t set, bool rotation, float amplitude,
                                            float frequency, float roughness);
}

// ---- Level list ---------------------------------------------------------------------------------

// names[index] of a checked std::vector.
static inline String_t& NameAt(StdVector<String_t>& names, int32_t index)
{
    if (names.first == nullptr || (uint32_t)index >= (uint32_t)(names.last - names.first)) {
        _invalid_parameter_noinfo_00618954();
    }
    return names.first[index];
}

// Puts the names of the levels from number firstLevel on in playing order and numbers them.
// Folders called Axx_i or Axx_i_..., Axx_... and Axx_o or Axx_o_... are the intro, the level and the outro of level xx;
// the three get the same number. All other names follow, each with a number of its own.
// @fn 0x005463C0 void(s0)
extern "C" void BuildLevelTable_005463C0(int32_t firstLevel)
{
    StdVector<String_t> names;
    names.first = nullptr;
    names.last = nullptr;
    names.end = nullptr;
    for (int32_t i = firstLevel; i < g_NumLevels_006EC99C; i++) {
        String_t name;
        String_t_String_t_005FDE50(&name, g_LevelNames_006EBF90[i].text);
        vector_String_t_push_back_00546290(&names, &name);
        String_t_Dtor_005FDB40(&name);
    }

    int32_t slot = firstLevel;
    int32_t levelNumber = 0;

    // Moves a name to the next slot of the table and empties it in the list.
    auto place = [&](int32_t index) {
        g_LevelNumbers_006EC9A0[slot] = levelNumber;
        strncpy(g_LevelNames_006EBF90[slot].text, NameAt(names, index).text, sizeof(LevelName));
        slot++;
        CStrId_t_SetString_005FDD60(&NameAt(names, index), "");
    };

    for (int32_t number = 0; number < 128; number++) {
        int32_t intro = kNotFound;
        int32_t level = kNotFound;
        int32_t outro = kNotFound;
        char digits[3];  // from 100 on without a terminator, and only the first two are compared
        _snprintf(digits, sizeof(digits), "%02d", number);

        for (int32_t i = 0; i < g_NumLevels_006EC99C - firstLevel; i++) {
            if (NameAt(names, i).length < 5) {
                continue;
            }
            if (NameAt(names, i).text[0] != 'a' && NameAt(names, i).text[0] != 'A') {
                continue;
            }
            if (NameAt(names, i).text[1] != digits[0] || NameAt(names, i).text[2] != digits[1] ||
                NameAt(names, i).text[3] != '_') {
                continue;
            }
            if (NameAt(names, i).length != 5 && NameAt(names, i).text[5] != '_') {
                level = i;
            } else if (NameAt(names, i).text[4] == 'i' || NameAt(names, i).text[4] == 'I') {
                intro = i;
            } else if (NameAt(names, i).text[4] == 'o' || NameAt(names, i).text[4] == 'O') {
                outro = i;
            }
        }

        if (intro != kNotFound) {
            place(intro);
        }
        if (level != kNotFound) {
            place(level);
        }
        if (outro != kNotFound) {
            place(outro);
        }
        if (level != kNotFound) {
            levelNumber++;
        }
    }

    // The names that are left.
    for (int32_t i = 0; i < (names.first ? (int32_t)(names.last - names.first) : 0); i++) {
        if (NameAt(names, i).length != 0) {
            g_LevelNumbers_006EC9A0[slot] = levelNumber++;
            strncpy(g_LevelNames_006EBF90[slot].text, NameAt(names, i).text, sizeof(LevelName));
            slot++;
        }
    }

    if (names.first != nullptr) {
        String_t* last = names.last;
        for (String_t* name = names.first; name != last; name++) {
            String_t_Dtor_005FDB40(name);
        }
        Mem_Free_00580EF0(names.first);
    }
}

// ---- Mirror -------------------------------------------------------------------------------------

// Finds out whether the chosen mirror is in view and which part of the screen it covers. The mirror
// is taken as a flat rectangle: its collision box, squashed along the thinnest side.
// @fn 0x005C4710 void()
extern "C" void UpdateMirrorVisibility_005C4710()
{
    g_DrawReflections_00789462 = false;
    if (g_Mirror_00789494 == nullptr) {
        return;
    }
    CEntity_UpdateBoundingCentre_004E3450(g_Mirror_00789494);
    if (Sphere_TestSphere_004D8540(&g_ViewSphere_0077D748, &g_Mirror_00789494->boundCentre) == 0) {
        return;
    }
    CEntity* mirror = g_Mirror_00789494;
    if (ViewFrustum_t_DrawPlaneQuad_0041CAB1(&g_ViewFrustum_0077D6B0, (uint8_t*)mirror->typeData + 0x10C,
                                             &mirror->boundCentre, &((Clump_t*)mirror->clump)->rootFrame->local,
                                             &AT(int32_t, mirror, 0x68)) == 0) {
        return;
    }

    mirror = g_Mirror_00789494;
    g_DrawReflections_00789462 = true;
    if (mirror->collisionObject == nullptr) {
        return;
    }
    ColBox_t* box = ((CColData*)mirror->collisionObject)->instance->orientedBox;
    if (box == nullptr) {
        g_DrawReflections_00789462 = false;
        return;
    }

    Vec4 boxMin = {};
    Vec4 boxMax = {};
    Vec3_TransformBy_00580410(&boxMin, &box->min, AT(Matrix*, box, 0x20));
    Vec3_TransformBy_00580410(&boxMax, &box->max, AT(Matrix*, box, 0x20));

    int32_t thinnest = -1;
    float thickness = kFloatMax;
    float sizeX = (float)fabs((float)((double)boxMax.x - boxMin.x));
    if (sizeX < thickness) {
        thickness = sizeX;
        thinnest = 0;
    }
    float sizeY = (float)fabs((float)((double)boxMax.y - boxMin.y));
    if (sizeY < thickness) {
        thickness = sizeY;
        thinnest = 1;
    }
    float sizeZ = (float)fabs((float)((double)boxMax.z - boxMin.z));
    if (sizeZ < thickness) {
        thinnest = 2;
    }
    if (thinnest == 0) {
        boxMin.x = boxMax.x;
    } else if (thinnest == 1) {
        boxMin.y = boxMax.y;
    } else if (thinnest == 2) {
        boxMin.z = boxMax.z;
    }
    bool isFlat = thinnest == 1;  // lies like a floor

    Vec4 corners[4];
    Vec4 screen[4];
    VectorConstructorIterator_004149D0(corners, sizeof(Vec4), 4, (void*)&Vec4Zero_00414A50);
    VectorConstructorIterator_004149D0(screen, sizeof(Vec4), 4, (void*)&Vec4Zero_00414A50);
    corners[0] = boxMin;
    Vec4 corner;
    if (isFlat) {
        corner = {boxMin.x, boxMin.y, boxMax.z, 0.0f};
    } else {
        corner = {boxMin.x, boxMax.y, boxMin.z, 0.0f};
    }
    Vec4_t_Set_00414BF0(&corners[1], &corner);
    corners[2] = boxMax;
    if (isFlat) {
        corner = {boxMax.x, boxMax.y, boxMin.z, 0.0f};
    } else {
        corner = {boxMax.x, boxMin.y, boxMax.z, 0.0f};
    }
    Vec4_t_Set_00414BF0(&corners[3], &corner);

    for (int32_t i = 0; i < 4; i++) {
        Vec4& point = screen[i];
        int32_t inRange = WorldToScreen_005C3EE0(&corners[i], &point);
        Camera_t* camera = g_Camera_00789488;
        float nearClip = camera->nearClip;
        if (inRange == 0 && nearClip > point.z) {
            // Too close or behind: project it as if it were on the near plane.
            point.z = nearClip;
            float width = (float)GetScreenWidth_0042EC26();
            float height = (float)(int32_t)GetScreenHeight_005B7840();
            Vec2& offset = AT(Vec2, camera, 0xE8);  // always zero
            offset.x = 0.0f;
            offset.y = 0.0f;
            float scale = (float)(1.0 / point.z);
            point.x = (float)((double)scale * width * point.x);
            point.y = (float)((double)scale * height * point.y);
            point.x = offset.x + point.x;
            point.y = offset.y + point.y;
        }
        point.y = 1.0f - point.y;
    }

    float minX = kFloatMax;
    float minY = kFloatMax;
    float maxX = -kFloatMax;
    float maxY = -kFloatMax;
    for (int32_t i = 0; i < 4; i++) {
        if (screen[i].x < minX) {
            minX = screen[i].x;
        }
        if (screen[i].y < minY) {
            minY = screen[i].y;
        }
        if (screen[i].x > maxX) {
            maxX = screen[i].x;
        }
        if (screen[i].y > maxY) {
            maxY = screen[i].y;
        }
    }
    g_ScreenMinX_007894FC = minX > 0.0f ? minX : 0.0f;
    g_ScreenMinY_00789500 = minY > 0.0f ? minY : 0.0f;
    g_ScreenMaxX_00789504 = maxX < 1.0f ? maxX : 1.0f;
    g_ScreenMaxY_00789508 = maxY < 1.0f ? maxY : 1.0f;
}

// ---- Loading ------------------------------------------------------------------------------------

// Moves the loading bar on. The original also passes the camera and the name of the step that
// follows, but the function no longer uses them.
static void LoadingStep(const char* /*name*/)
{
    LoadingScreen_Advance_0053E180();
}

// Loads a level and sets up everything it needs, from sounds to entities. With
// g_ContinueSavedLevel set the entities, the inventory and the statistics come from the save.
// Returns 0 when one of the files cannot be loaded.
// @fn 0x005C6670 eax(s0)
extern "C" int32_t LoadLevel_005C6670(const char* levelName)
{
    SetCrawlEnabled_00515490(0);
    Sub_0053F5A0(0);
    g_Unknown_006E5FC8 = 15.0f;
    g_IgnoreStreaming_00704FF4 = 1;
    g_SkipWorldLoadedCheck_00706380 = 1;
    g_GameState_006D3834 = GetLevelNameType_005C3200(levelName);
    SetAnimTranslationScale_004AF880(g_GameState_006D3834 != kGameStatePlaying);
    g_InlineColoursEnabled_006A320C = (uint32_t)SaveProfile_t_GetDifficulty_00547CC0() == 0;
    DisableCheatsInNewLevel_0056F180();
    RadarIcon_RemoveAll_0040DC53();
    g_HeapBytesBeforeLevel_00789454 = GetHeap_00580E30()->currentBytes;
    ClearTransparentList_005C5BD0();
    g_MarkerTarget_00758708 = nullptr;
    g_0076F4BD = 0;
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x14), g_GameApp_0079E700->platform);
    Clock_t_Start_004B1820();
    Clock_t_ResetFrameCounters_007D2A70();
    CallThis<void>(VFUNC(g_GameApp_0079E700->platform, 0x10), g_GameApp_0079E700->platform);

    CText_LoadLevelText_0056B3F0(&g_LevelText_0075FC88);
    Sub_0053E1A0();
    LoadingBar_t_DrawLoadingScreen_0041E6DE(LoadingBar_t_GetInstance_0042E162(), 0, 0);
    Sub_0053E1A0();
    g_LoadingStep_0075B85C = 0;
    g_LoadingSteps_0075B858 = 43;
    g_LevelEnded_007894AC = 0;
    ResetHudForLevel_0053E1E0();
    Goals_Clear_00547BD0();
    HudManager_t_Reset_0055A320(HudManager_t_GetInstance_0041CD6C());
    NullStub_004E1150();
    EntityShadowManager_InitLevel_005BE330(EntityShadowManager_GetInstance_00403076());
    bool keepPlayerDamage =
        g_ContinueSavedLevel_0075B71C != 0 && AT(int32_t, g_SaveProfile_007604B0, kHasLevelStatsOffset) != 0;
    CharDamage_t_Reset_005B9840(CharDamage_t_GetInstance_005B8D00(), !keepPlayerDamage);

    LoadingStep("");
    CStrId_t_SetString_005FDD60(&g_LevelName_007895E4, levelName);
    LoadingStep("Console Create");
    AlwaysTrue_004202E6();
    LoadingStep("Load sample banks");
    if (g_GameState_006D3834 == kGameStatePlaying) {
        cSampleManager_LoadLevelBanks_007D6040(&g_SampleManager_006FC2E0);
    }
    LoadingStep("Load speech stream partition");
    if (g_GameState_006D3834 == kGameStatePlaying) {
        cSpeechManager_LoadLevel_004CCFC0(cSpeechManager_GetInstance_004CB2A0());
    }
    LoadingStep("Load audio stream partition");
    cMusicManager_LoadLevelStreams_004C7EE0(&g_MusicManager_006FC1B8);
    LoadingStep("Load resource2.glg");
    AmbientStreamManager_t_LoadLevelConfig_004B2140(AmbientStreamManager_t_GetInstance_007D2B60());
    LoadingStep("levelSetupFromIni");
    LevelSettings_t& settings = g_LevelSettings_00789510;
    LevelSettings_t_Load_005C9ED0(&settings);
    CColourRamp_t_PushRamp_00606B80(RAMP_BASE, settings.baseRampTexture.text, settings.baseRampRow, 0.0f);
    CColourRamp_t_PushRamp_00606B80(RAMP_BOOKEND, settings.bookendRampTexture.text, settings.bookendRampRow, 0.0f);

    LoadingStep("Anim Manager Init");
    if (LoadAnimFile_007D2450() == 0) {
        return 0;
    }
    NullStub_004E1150();
    LoadingStep("Compiling material script");
    MaterialManager_t_LoadMatBin_005BC820(&g_MaterialTypes_0077E918);
    LoadingStep("SetWorld");
    if (CreateWorld_005C3D00() == 0) {
        return 0;
    }
    LoadingStep("Proj Man Init");
    LoadingStep("Weapon Man Init");
    CWeaponManager_t_Init_00605A70();
    if (g_GameState_006D3834 != kGameStatePlaying) {
        CutsceneCamera_t_Load_00583E90(&g_CutsceneCamera_0077E640);
    }
    LoadingStep("Script Loader Init");
    LoadLevelScripts_005DEEC0();
    FlagSet20_t_Clear_005D1060(&g_LevelFlags_0078D660);

    // The flag stays set if loading fails here or at the entities below.
    g_SavedMemPhaseFlag_0076CEFC = g_MemPhaseFlag_006B324C;
    g_MemPhaseFlag_006B324C = 1;
    LoadingStep("Entity Manager : Init Archetypes");
    if (LoadAllTypeData_004EC430() == 0) {
        return 0;
    }
    g_MemPhaseFlag_006B324C = g_SavedMemPhaseFlag_0076CEFC;
    LoadingStep("ColData Init");
    InitContactPools_004D0E10();
    LoadingStep("Debug Rastger Init");
    LoadingStep("Tester Hook Init");
    NullStub_004E1150();

    // Start with the camera in the middle of the world.
    LoadingStep("Graph Post Init");
    World_t* world = GetWorld_005C31C0(false);
    Vec4 worldMin = {world->boxMin[0], world->boxMin[1], world->boxMin[2], world->boxMin[3]};
    Vec4 worldSize = {world->boxMax[0], world->boxMax[1], world->boxMax[2], world->boxMax[3]};
    Vec3_Sub_0060D830(&worldSize, &worldSize, &worldMin);
    worldMin = {world->boxMin[0], world->boxMin[1], world->boxMin[2], world->boxMin[3]};
    Vec4 halfSize;
    Vec4* half = VectorDivide_004AFA00(&halfSize, &worldSize, 2.0f);
    Vec4 centre = {};
    Vec3_Add_0060D800(&centre, &worldMin, half);
    Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
    cameraFrame->local.m[3][0] = centre.x;
    cameraFrame->local.m[3][1] = centre.y;
    cameraFrame->local.m[3][2] = centre.z;
    cameraFrame->local.m[3][3] = centre.w;
    Frame_t_MarkDirty_005C0820(cameraFrame);

    LoadingStep("Breaking glass init");
    CGlass_t_Init_005E1520();
    LoadingStep("Game map init");
    Map_Reset_0054CA50();
    LoadingStep("Decals init");
    CDecals_t_Init_005E4BA0();
    LureTrajectory_t_Init_005FC520(&g_LureTrajectory_007970A8);
    LoadingStep("Shadow init");
    LoadingStep("Blood init");
    LoadingStep("Light cone init");
    LoadingStep("Game inventory init");
    Inventory_Reset_0054C320();
    LoadingStep("Script Manager Init");
    LoadingStep("Scene Level Load Complete");
    LoadingStep("Lets Play!");
    LoadingStep("Mod HouseKeep");
    AISystem_t_Initialise_00569C00(&g_AISystem_0075F720);
    LoadingStep("LoadGraph");
    if (LoadGraph_005C3250(g_GraphName_007595A4.text, true) == 0) {
        return 0;
    }

    g_SavedMemPhaseFlag_0076CEFC = g_MemPhaseFlag_006B324C;
    g_MemPhaseFlag_006B324C = 1;
    LoadingStep("Entity Man : Init Instances");
    if (g_ContinueSavedLevel_0075B71C != 0) {
        g_RestoreEntityStates_0075754A = 1;
        InitLevelEntities_004ECAF0(0);
        RestoreInventory_0056A720((SavedSlot_t*)(g_SaveProfile_007604B0 + kSavedInventoryOffset));
        CPlayer_SaveInventory_00598210(g_Player_00789490);
    } else if (InitLevelEntities_004ECAF0(1) == 0) {
        return 0;
    }
    g_MemPhaseFlag_006B324C = g_SavedMemPhaseFlag_0076CEFC;
    LoadingStep("Init the light flare FX");
    CCoronas_t_RegisterLevelLights_005E9820();
    LoadingStep("Graph Darkness Calc");
    Graph_InitNodeLights_00417EF0();
    Graph_ApplyObjectConnections_00416D90();
    LoadingStep("CutScene init");
    InitCutscenes_005D06E0();

    void* memory = Mem_Alloc_00580ED0(1);
    g_Unknown_00789474 = memory != nullptr ? ReturnThis_0056ABD0(memory) : nullptr;
    FadedEntityRenderer_t_Reset_00587870(FadedEntityRenderer_t_GetInstance_00587AC0());
    g_LevelOutcome_006D3830 = kLevelOutcomeNone;
    SetMessageScreen_00549490(0);
    g_Unknown_0075D050 = 0;
    CPlayer_ClearSavedInventory_00598370();
    CPlayer* player = g_Player_00789490;
    AT(int32_t, player, 0x10FC) = 0;  // time the level ended
    AT(int32_t, player, 0x10F8) = 0;  // time from which play time is counted
    AT(int32_t, g_Player_00789490, 0x10F8) = g_ClockPrevTimeMs_006ECE58;
    ResetAll_005B36E0();
    CPlayer_SetTargetPitch_0059D690(g_Player_00789490, kFloatMax);  // no target
    g_Player_00789490->playerFlags |= kPlayerFlag8000000;

    if (g_ContinueSavedLevel_0075B71C != 0) {
        CMhGlobalData_RestoreLevelStats_0056BCA0(&g_GlobalData_007604AC);
    } else {
        AT(int32_t, g_SaveProfile_007604B0, kHasLevelStatsOffset) = 0;
        CMhGlobalData_StoreLevelStats_0056BD90(&g_GlobalData_007604AC);
    }
    cDMAudio_SetMusicMode_004C58A0(1);
    BspTriangleCheckInitialize_005CC340();
    g_WorldLightChanged_0075B77C = 1;
    UnloadLoadingTextures_0053E1B0();
    GetHeap_00580E30();
    NullStub_004E1150();
    ClearMouseState_004B00B0();
    g_IgnoreStreaming_00704FF4 = 0;
    g_SkipWorldLoadedCheck_00706380 = 0;
    ApplyCheatsToPlayer_0056F1B0();
    CColourRamp_t_Restore_00606B60(RAMP_3);
    return 1;
}

// ---- Camera settings ----------------------------------------------------------------------------

// Reads the keys of the [CAM_SETTINGS] block. All values go to the player camera.
// @fn 0x005C87E0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseCamSettings_005C87E0(LevelSettings_t* /*self*/, CIniFileHandler* ini)
{
    // Three numbers each: amplitude, frequency and roughness.
    static const struct {
        const char* key;
        int32_t set;
        bool rotation;
    } kShakeKeys[] = {
        {"CAM_SHAKE_LAT_STAND", SHAKE_STAND, false},
        {"CAM_SHAKE_ROLL_STAND", SHAKE_STAND, true},
        {"CAM_SHAKE_LAT_SNEAKWALK", SHAKE_SNEAK_WALK, false},
        {"CAM_SHAKE_ROLL_SNEAKWALK", SHAKE_SNEAK_WALK, true},
        {"CAM_SHAKE_LAT_SNEAKRUN", SHAKE_SNEAK_RUN, false},
        {"CAM_SHAKE_ROLL_SNEAKRUN", SHAKE_SNEAK_RUN, true},
        {"CAM_SHAKE_LAT_SPRINT", SHAKE_SPRINT, false},
        {"CAM_SHAKE_ROLL_SPRINT", SHAKE_SPRINT, true},
        {"CAM_SHAKE_LAT_CRAWL", SHAKE_CRAWL, false},
        {"CAM_SHAKE_ROLL_CRAWL", SHAKE_CRAWL, true},
        {"CAM_SHAKE_LAT_EXECUTION", SHAKE_EXECUTION, false},
        {"CAM_SHAKE_ROLL_EXECUTION", SHAKE_EXECUTION, true},
        {"CAM_SHAKE_LAT_SCRIPTED_DEFAULT", SHAKE_SCRIPTED_DEFAULT, false},
        {"CAM_SHAKE_ROLL_SCRIPTED_DEFAULT", SHAKE_SCRIPTED_DEFAULT, true},
    };

    PlayerCamera_t* camera = &g_PlayerCamera_0076F240;
    String_t key;
    String_t_String_t_005FDDF0(&key, 256);
    Vec4 value = {};

    auto is = [&](const char* name) { return String_t_Equals_005FDA80(&key, name); };
    auto readValue = [&]() { CIniFileHandler_ReadVec3_0053B490(ini, &value.x, &value.y, &value.z); };
    auto readFloat = [&]() {
        float number = 0.0f;
        CIniFileHandler_ReadFloat_0053B260(ini, &number);
        return number;
    };

    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (is("CAM_POS_OFFSET_FROM_PLAYER")) {
            readValue();
            PlayerCamera_t_SetLookAtOffset_00591030(camera, &value);
        } else if (is("REV_CAM_POS_OFFSET_FROM_PLAYER")) {
            readValue();
            PlayerCamera_t_SetPositionOffset_00590FD0(camera, &value);
        } else if (is("CAM_LOOKAT_OFFSET_FROM_PLAYER")) {
            readValue();
            PlayerCamera_t_SetThirdOffset_00591090(camera, &value);
        } else if (is("CAM_DEFAULT1")) {
            Vec4& offset = g_DefaultOffset_0076F2F0;
            CIniFileHandler_ReadVec3_0053B490(ini, &offset.x, &offset.y, &offset.z);
        } else if (is("CAM_DEFAULT2")) {
            Vec4& offset = g_AimOffset_0076F300;
            CIniFileHandler_ReadVec3_0053B490(ini, &offset.x, &offset.y, &offset.z);
        } else if (is("CAM_MIN_HEIGHT")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_FollowHeight_0076F2BC);
        } else if (is("CAM_CROUCH_AIM_HEIGHT")) {
            g_CrouchCameraHeight_0076F850 = readFloat();
        } else if (is("CAM_CROUCH_CAM_HEIGHT")) {
            g_CrouchCameraHeight_0076F854 = readFloat();
        } else if (is("CAM_DIVE_HEIGHT")) {
            Sub_00591120(camera, readFloat());
        } else if (is("CAMERA_DEFAULT_ZOOM")) {
            Sub_00591140(camera, readFloat());
        } else {
            for (const auto& shake : kShakeKeys) {
                if (!is(shake.key)) {
                    continue;
                }
                readValue();
                PlayerCamera_t_SetShakeParams_00591160(camera, shake.set, shake.rotation, value.x, value.y, value.z);
                if (shake.set == SHAKE_SCRIPTED_DEFAULT) {
                    PlayerCamera_t_SetShakeParams_00591160(camera, SHAKE_SCRIPTED, shake.rotation, value.x, value.y,
                                                           value.z);
                }
                break;
            }
        }
    }
    String_t_Dtor_005FDB40(&key);
}
