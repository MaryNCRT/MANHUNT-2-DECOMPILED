// Level life cycle: loading and shutting down the world and its lights, ending, quitting and pausing
// a level, the camera view set-up, and the parts of LevelSettings_t read from the level's settings file.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityInstanceStore_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CEntityLightTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CMhGlobalData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CText.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/HudManager_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/LightConeConfig_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"

// MSVC std::vector of pointers.
struct PointerVector {
    void* unk_0;
    void** begin;
    void** end;
    void** capacityEnd;
};

// What ColResult_t::entity points to after a hit on the world.
struct WorldTriangleHit {
    uint8_t unk_0[0x10];
    int32_t index;  // in the sector's triangles
};

enum LevelOutcome {
    LEVEL_FAILED = 0,
    LEVEL_COMPLETED = 1,
    LEVEL_QUIT = 3,
    LEVEL_RESTART = 4,  // the level is reset and played again (see CApp_ProcessState, 004B1470)
};

static const int32_t kHitEntity = 8;               // ColResult_t::hitKind
static const int32_t kRenderState_FogEnable = 0x15;
static const int32_t kNumWeatherTypes = 7;
static const float kFloatMax = 3.4028234663852886e+38f;
static const uint32_t kKeyCapacity = 0x100;

extern "C" {
extern int32_t g_InstFileLoaded_00757584;
extern CEntity** g_EntityInstances_00757520;
extern PtrList_t g_TypeDataList_00757604;

extern Light_t* g_WorldLight_00788BF4;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_WorldLight_00788BE8;
extern Light_t* g_ExtraWorldLight_00788BF0;
extern int32_t g_LightsChanged_00788BE0;
extern FixedPool_t g_FramePool_00788BC4;

extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;
extern DataStreamManager* g_DataStreamManager_0078946C;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern World_t* g_World_0078947C;
extern World_t* g_SecondWorld_00789480;
extern World_t* g_AlphaWorld_00789484;
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern PointerVector g_RenderQueueA_007894C8;
extern PointerVector g_RenderQueueB_007895BC;
extern PointerVector g_RenderQueueC_007894E4;
extern LevelSettings_t g_LevelSettings_00789510;
extern bool g_TransparentEntitiesChanged_006D3838;
extern int32_t g_Unknown_006D4904;

extern int32_t g_LevelEnded_007894AC;
extern int32_t g_LeaveLevel_007894A0;
extern int32_t g_LevelOutcome_006D3830;  // LevelOutcome
extern int32_t g_MenuFrames_00789450;  // frames since the level ended
extern int32_t g_Paused_0078949C;
extern int32_t g_PausedBefore_007895FC;  // (?) a pause was already on when another one was asked for
extern bool g_Unknown_0076E5B3;          // like g_Paused, stops the game clock
extern bool g_Unknown_0076E5D8;
extern bool g_Unknown_0076F4BC;
extern int32_t g_Unknown_0078FB4C;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_InputEnabled_006B17C4;
extern int32_t g_MessageBoxOpen_0075C948;
extern int32_t g_MessageScreen_0075CD2C;
extern CText g_GlobalText_0075FC9C;

extern CMhGlobalData g_GlobalData_007604AC;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_ClockPrevTimeMs_006ECE58;
extern int32_t g_SavedPlayTime_0076E458;
extern int32_t g_LevelMinutes_0075CD14;
extern int32_t g_LevelSeconds_0075CD18;
extern int32_t g_Unknown_0075D050;
extern int32_t g_CountdownMinutes_0075B72C;
extern int32_t g_CountdownSeconds_0075B730;
extern int32_t g_CountdownShown_0075B724;
extern int32_t g_CountdownActive_0075B728;

extern Vec2 g_ViewWindow_007894C0;
extern float g_ReferenceWidth_006D32AC;
extern float g_ReferenceHeight_006D332C;
extern bool g_Unknown_0077E654;  // turns the view angle scale off
extern float g_ViewScaleX_007895EC;
extern float g_ViewScaleY_007895F0;
extern float g_ViewOffsetX_007895F4;
extern float g_ViewOffsetY_007895F8;
extern float g_ViewScale_00788C4C;
extern float g_ViewAngleX_0077D6A4;  // degrees
extern float g_ViewAngleY_0077D6A8;
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern CSphere_t g_ViewSphere_0077D748;  // around the view frustum

extern float g_WeatherFarClip_006D8D38;
extern float g_WeatherFogStart_006D8D3C;

// One value per weather type.
extern float g_LiveFarClip_00796238[kNumWeatherTypes];
extern float g_LiveFogStart_0079621C[kNumWeatherTypes];
extern int32_t g_LiveSkyRed_007961A4[kNumWeatherTypes];
extern int32_t g_LiveSkyGreen_00796094[kNumWeatherTypes];
extern int32_t g_LiveSkyBlue_007961F8[kNumWeatherTypes];
extern int32_t g_LiveCloudRed_0079613C[kNumWeatherTypes];
extern int32_t g_LiveCloudGreen_00796184[kNumWeatherTypes];
extern int32_t g_LiveCloudBlue_007961DC[kNumWeatherTypes];
extern bool g_AvoidWeather_00796050[kNumWeatherTypes];

// The art filter: 0 indoors, 1 cloudy, 2 rainy, 3 foggy, 4 clear.
extern float g_LiveArtFilterRadius_0075B1D4[5];
extern int32_t g_LiveArtFilterRed_0075B1E8[5];
extern int32_t g_LiveArtFilterGreen_0075B1FC[5];
extern int32_t g_LiveArtFilterBlue_0075B210[5];

extern int32_t g_ArtFilterEnabled_0075B17C;
extern int32_t g_DrugFilterEnabled_0075B258;
extern int32_t g_NightVisionFilterEnabled_0075B168;
extern int32_t g_Hit1FilterEnabled_0075B268;
extern int32_t g_Hit2FilterEnabled_0075B28C;
extern int32_t g_Hit3FilterEnabled_0075B2BC;
extern int32_t g_AaFilterEnabled_0075B160;
extern float g_AaFilterRadius_0075B164;
extern int32_t g_FilterRed_0075B248;
extern int32_t g_FilterGreen_0075B24C;
extern int32_t g_FilterBlue_0075B250;
extern int32_t g_NightVisionRed_0075B170;
extern int32_t g_NightVisionGreen_0075B174;
extern int32_t g_NightVisionBlue_0075B178;

extern CTypeData* g_SunlightType_0078B2A0;
extern bool g_SunlightCreated_0078B2A4;
extern const char* g_SunlightName_006D490C;  // "SUNLIGHT"
extern int32_t g_FrameCounter_00697ED4;
extern uint8_t vt_CEntityLightTypeData_0065B95C[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x004E9900 eax(s0,s1,s2:b)
CEntity* ParseEntityInstance_004E9900(void* data, uint32_t size, bool store);
// @abi 0x004E8B00 void(s0)
void CEntity_SetPedTypeGlobal_004E8B00(CEntity* entity);

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x00597D90 eax(ecx,s0,s1,s2)
int32_t Sub_00597D90(ColLine_t* self, ColResult_t* result, float* distance, word_t a3);
// Returns colour.
// @abi 0x005CFE00 eax(ecx,s0,s1,s2)
Vec4* WorldSector_t_GetColourAtPoint_005CFE00(WorldSector_t* self, Vec4* colour, int32_t triangle, const Vec3* point);

// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x005981F0 void(ecx)
void CPlayer_UpdatePlayTime_005981F0(CPlayer* self);
// @abi 0x00549250 void(s0)
void SetLevelTime_00549250(uint32_t milliseconds);
// @abi 0x0056A8D0 void(s0)
void StoreLevelResult_0056A8D0(int32_t seconds);
// @abi 0x00549490 eax(s0)
word_t SetMessageScreen_00549490(int32_t screen);
// @abi 0x0041CD6C eax()
HudManager_t* HudManager_t_GetInstance_0041CD6C();
// @abi 0x005895A0 void()
void ResetTextOverlays_005895A0();
// @abi 0x00547650 void()
void Sub_00547650();
// @abi 0x00548DE0 eax()
int32_t Menu_Accept_00548DE0();
// @abi 0x00548F30 eax()
int32_t Menu_Back_00548F30();
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x0056B730 eax(ecx,s0,s1)
void* CText_GetText_0056B730(CText* self, const char* key, int32_t* outDuration);
// @abi 0x005491F0 void(s0,s1,s2,s3,s4,s5)
void MessageBox_Ask2_005491F0(void* question, void* no, void* yes, int32_t a4, int32_t a5, int32_t a6);
// @abi 0x005478B0 eax()
int32_t MessageBox_GetResult_005478B0();
// @abi 0x00598370 void()
void CPlayer_ClearSavedInventory_00598370();
// @abi 0x005C37A0 eax()
int32_t IsPauseRequested_005C37A0();
// @abi 0x005C45E0 void()
void PauseGame_005C45E0();
// @abi 0x004E08D0 eax()
int32_t ReturnZero_004E08D0();

// @abi 0x00522BD0 void(ecx,s0)
void SetViewWindow_00522BD0(Camera_t* self, const Vec2* window);
// @abi 0x00433756 void(ecx,s0,s1,s2)
void ViewFrustum_t_Set_00433756(ViewFrustum_t* self, float fovX, float fovY, float distance);
// @abi 0x004D32C0 void(ecx)
void ViewFrustum_t_SetPlanePointers_004D32C0(ViewFrustum_t* self);
// @abi 0x004D3740 void(ecx)
void ViewFrustum_t_UpdatePlanes_004D3740(ViewFrustum_t* self);
// @abi 0x004D3C30 void(ecx,s0)
void ViewFrustum_t_UpdateCorners_004D3C30(ViewFrustum_t* self, CSphere_t* bounds);
// @abi 0x004E2940 eax(ecx,s0)
Matrix* GetScreenMatrix_004E2940(Camera_t* camera, Matrix* out);
// @abi 0x0042EC26 eax()
int32_t GetScreenWidth_0042EC26();
// @abi 0x005B7840 eax()
int32_t GetScreenHeight_005B7840();
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);

// Callers also pass the camera and the name of the loading step; it reads neither.
// @abi 0x0053E180 void()
void LoadingScreen_Advance_0053E180();
// @abi 0x00585A00 eax(ecx,s0:b)
World_t* StreamedLevelSectorManager_GetCurrentWorld_00585A00(StreamedLevelSectorManager* self, bool second);
// @abi 0x00422886 eax(s0)
World_t* World_t_LoadWorldFile_00422886(int32_t scene);
// @abi 0x00584DE0 eax(ecx)
StreamedLevelSector* StreamedLevelSector_StreamedLevelSector_00584DE0(StreamedLevelSector* self);
// @abi 0x005850B0 void(ecx,s0,s1)
void StreamedLevelSector_SetWorlds_005850B0(StreamedLevelSector* self, World_t* first, World_t* second);
// @abi 0x005CC630 void(ecx)
void World_t_BuildVisibilityMasks_005CC630(World_t* self);
// @abi 0x004E26F0 void(s0)
void Grid_SetBounds_004E26F0(World_t* world);
// @abi 0x005CC2C0 void(s0)
void World_t_SetCamera_005CC2C0(Camera_t* camera);
// @abi 0x005C1620 eax(s0)
int32_t InitWorldLights_005C1620(World_t* world);
// @abi 0x005C71D0 void(ecx)
void LevelSettings_t_ApplyClipPlanes_005C71D0(LevelSettings_t* self);
// @abi 0x004EA420 void()
void UpdateAllAmbientLight_004EA420();
// @abi 0x005CF160 void()
void AssignEntitySectors_005CF160();
// @abi 0x004EA4C0 void()
void UpdateStaticSectors_004EA4C0();
// @abi 0x005B7FC0 void(s0)
void Camera_t_Destroy_005B7FC0(Camera_t* camera);

// @abi 0x0060BFC0 eax(s0,s1)
word_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x005B7850 void(ecx,s0,s1,s2)
void SetFogState_005B7850(Camera_t* camera, float fogStart, float fogEnd, const uint8_t* colour);

// @abi 0x005FDA60 eax(ecx)
void* String_t_String_t_005FDA60(String_t* self);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE50 eax(ecx,s0)
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);

// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
// @abi 0x0053B260 eax(ecx,s0)
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
// @abi 0x0053B2E0 void(ecx,s0)
void CIniFileHandler_ReadBool_0053B2E0(CIniFileHandler* self, int32_t* result);
// @abi 0x0053B490 eax(ecx,s0,s1,s2)
int32_t CIniFileHandler_ReadVec3_0053B490(CIniFileHandler* self, float* x, float* y, float* z);
// @abi 0x0053B590 void(ecx,s0,s1,s2)
void CIniFileHandler_ReadInt3_0053B590(CIniFileHandler* self, int32_t* a, int32_t* b, int32_t* c);
// @abi 0x0053B640 void(ecx,s0,s1,s2,s3)
void CIniFileHandler_ReadFloat4_0053B640(CIniFileHandler* self, float* a, float* b, float* c, float* d);
// @abi 0x0053B670 void(ecx,s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
void CIniFileHandler_ReadFloat12Int_0053B670(CIniFileHandler* self, float* f0, float* f1, float* f2, float* f3,
                                             float* f4, float* f5, float* f6, float* f7, float* f8, float* f9,
                                             float* f10, float* f11, int32_t* number);
// @abi 0x0053B6D0 void(ecx,s0)
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
// @abi 0x0053B8F0 void(ecx,s0)
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);

// @abi 0x005E8320 void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9,s10,s11,s12)
void CFogPatch_t_AddArea_005E8320(float f0, float f1, float f2, float f3, float f4, float f5, float f6, float f7,
                                  float f8, float f9, float f10, float f11, int32_t number);
// @abi 0x005FC000 void(s0)
void AddLightConeConfig_005FC000(const LightConeConfig_t* config);
// @abi 0x004149D0 void(s0,s1,s2,s3)
void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);
// @abi 0x005C96D0 eax(ecx)
void* VectorConstruct_005C96D0(void* self);

// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, word_t classId);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x0052E620 eax(ecx,s0)
CEntityLight* CEntityLight_CEntityLight_0052E620(CEntityLight* self, void* typeData);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);
// @abi 0x0052D810 void(ecx,s0)
void CEntityLight_SetLightType_0052D810(CEntityLight* self, int32_t type);
// @abi 0x0052D100 void(ecx,s0)
void CEntityLight_SetConeAngle_0052D100(CEntityLight* self, float degrees);
// @abi 0x0052D0E0 void(ecx,s0)
void CEntityLight_SetRadius_0052D0E0(CEntityLight* self, float radius);
// @abi 0x00403201 void(ecx,s0)
void CEntityLight_SetColour_00403201(CEntityLight* self, const Vec4* colour);
// @abi 0x0052D410 void(ecx)
void CEntityLight_TurnOn_0052D410(CEntityLight* self);
}

template <class T> static void Swap(T& a, T& b)
{
    T old = a;
    a = b;
    b = old;
}

// Creates the stored entity with this name and drops its entry; returns null when there is none.
// An entry's data starts with a string (with its zero, padded to a multiple of four bytes), then the entity's name.
// @fn 0x00523DF0 eax(ecx,s0)
extern "C" CEntity* CEntityInstanceStore_t_SpawnByName_00523DF0(CEntityInstanceStore_t* self, const char* name)
{
    for (int32_t i = 0; i != self->count; i++) {
        EntityInstance_t* entry = &self->entries[i];

        const char* text = (const char*)entry->data;
        int32_t length = 0;
        while (*text != '\0') {
            text++;
            length++;
        }
        int32_t partial = (length + 1) % 4;
        if (partial != 0) {
            text += 4 - partial;
        }
        char entryName[256];
        strncpy(entryName, text + 1, sizeof(entryName));
        if (strcmp(name, entryName) != 0) {
            continue;
        }

        bool wasLoaded = g_InstFileLoaded_00757584 != 0;
        g_InstFileLoaded_00757584 = entry->convertAxes;
        CEntity* entity = ParseEntityInstance_004E9900(entry->data, entry->size, false);
        g_InstFileLoaded_00757584 = wasLoaded;

        int32_t index = entry->instanceIndex;
        g_EntityInstances_00757520[index] = entity;
        entity->instanceIndex = index;
        CEntity_SetPedTypeGlobal_004E8B00(entity);

        // Move the entry to the end and free it there.
        self->count--;
        EntityInstance_t* last = &self->entries[self->count];
        Swap(last->data, entry->data);
        Swap(last->size, entry->size);
        Swap(last->instanceIndex, entry->instanceIndex);
        Swap(last->convertAxes, entry->convertAxes);

        last = &self->entries[self->count];
        Mem_Free_00580EF0(last->data);
        last->data = nullptr;
        last->size = 0;
        last->instanceIndex = -1;
        last->convertAxes = false;
        Mem_Free_00580EF0(nullptr);  // the empty entry that was assigned
        return entity;
    }
    return nullptr;
}

// Brightness of the ground within 10 units below a point: the average of the hit surface's colour, or of
// the ambient colour of the entity standing there; 0.5 when nothing is hit.
// @fn 0x00423364 st0(s0)
extern "C" float SampleGroundColour_00423364(const Vec4* point)
{
    Vec4 end = {0.0f, -10.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800((Vec3*)&end, (Vec3*)&end, (const Vec3*)point);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, point, &end);
    ColResult_t result;
    ColResult_t_Constructor_004DEB10(&result);
    float distance = kFloatMax;

    if (ColLine_t_FindWorldHit_004D5BC0(&line, &result, &distance)) {
        int32_t triangle = ((const WorldTriangleHit*)result.entity)->index;
        Vec4 colour;
        WorldSector_t_GetColourAtPoint_005CFE00((WorldSector_t*)result.worldSector, &colour, triangle, &result.point);
        return (float)(((double)colour.x + colour.y + colour.z) / 3.0);
    }
    if (Sub_00597D90(&line, &result, &distance, 1)) {
        // Any other kind of hit would crash here.
        const CEntity* entity = result.hitKind == kHitEntity ? result.entity : nullptr;
        return (float)(((double)entity->ambientColour.y + entity->ambientColour.x + entity->ambientColour.z) / 3.0);
    }
    return 0.5f;
}

static void DestroyLight(Light_t*& light)
{
    if (light == nullptr) {
        return;
    }
    if (light->world != nullptr) {
        World_t_RemoveLight_005CF530(light->world, light);
    }
    Frame_t* frame = light->frame;
    if (frame != nullptr) {
        g_LightsChanged_00788BE0 = 1;
        light->frame = nullptr;
        Frame_t_Destruct_005C0750(frame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
    }
    Mem_Free_00580EF0(light);
    light = nullptr;
}

// Takes the four global lights out of the world and frees them.
// @fn 0x005C19A0 void()
extern "C" void ShutdownWorldLights_005C19A0()
{
    DestroyLight(g_WorldLight_00788BF4);
    DestroyLight(g_EntityLight_00788BEC);
    DestroyLight(g_WorldLight_00788BE8);
    DestroyLight(g_ExtraWorldLight_00788BF0);
}

// Leaves the level: virtual 58 on a player who is still alive, and no pause any more.
static void LeaveLevel(LevelOutcome outcome)
{
    CPlayer* player = g_Player_00789490;
    g_LeaveLevel_007894A0 = 1;
    g_LevelOutcome_006D3830 = outcome;
    if (player->health > 0.0f) {
        CallThis<void>(VFUNC(player, 0x58), player, 0);
    }
    if (g_Paused_0078949C != 0) {
        g_Paused_0078949C = 0;
    }
}

// Ends the level once, with a LevelOutcome. A player who died cannot complete it.
// @fn 0x005C2EC0 void(s0)
extern "C" void EndLevel_005C2EC0(int32_t outcome)
{
    if (g_LevelEnded_007894AC != 0) {
        return;
    }
    g_LevelEnded_007894AC = 1;
    NullStub_004E1150();
    CPlayer_UpdatePlayTime_005981F0(g_Player_00789490);

    CPlayer* player = g_Player_00789490;
    if (outcome == LEVEL_COMPLETED && player->health <= 0.0f) {
        outcome = LEVEL_FAILED;
    }
    int32_t& levelEndTime = AT(int32_t, player, 0x10FC);
    if (levelEndTime == 0) {
        levelEndTime = g_ClockPrevTimeMs_006ECE58;
    }
    SetLevelTime_00549250(levelEndTime - AT(int32_t, player, 0x10F8) + g_SavedPlayTime_0076E458);

    switch (outcome) {
    case LEVEL_FAILED:
        if (g_InputEnabled_006B17C4 == 0) {
            g_InputEnabled_006B17C4 = 1;
        }
        g_LevelOutcome_006D3830 = LEVEL_FAILED;
        SetMessageScreen_00549490(1);
        HudManager_t_GetInstance_0041CD6C()->visible = false;
        g_Unknown_0075D050 = 0;
        g_CountdownMinutes_0075B72C = 0;
        g_CountdownSeconds_0075B730 = 0;
        g_CountdownShown_0075B724 = 0;
        g_CountdownActive_0075B728 = 0;
        ResetTextOverlays_005895A0();
        g_MenuFrames_00789450 = 0;
        break;

    case LEVEL_COMPLETED:
        g_SaveProfile_007604B0->currentLevel = -1;
        if (g_InputEnabled_006B17C4 == 0) {
            g_InputEnabled_006B17C4 = 1;
        }
        g_LevelOutcome_006D3830 = LEVEL_COMPLETED;
        NullStub_004E1150();
        // The original also passes five values that are never read: kills + executions (0077B444 + 0077B4B4),
        // executions, 0077B460, hunters (0075F760), and hunters minus the second hunter count (0075F75C).
        StoreLevelResult_0056A8D0(g_LevelMinutes_0075CD14 * 60 + g_LevelSeconds_0075CD18);
        g_MenuFrames_00789450 = 0;
        break;

    case LEVEL_RESTART:
        LeaveLevel(LEVEL_RESTART);
        Sub_00547650();
        break;
    }
}

// On the failed screen: after 30 frames accept restarts the level and back asks whether to quit.
// On the completed screen: marks the level as the last one completed, unless it is being replayed.
// @fn 0x005C3060 void()
extern "C" void UpdateQuitPrompt_005C3060()
{
    if (!g_Unknown_0076F4BC) {
        return;
    }

    if (g_LevelOutcome_006D3830 == LEVEL_COMPLETED) {
        SaveProfile_t* profile = (SaveProfile_t*)g_GlobalData_007604AC.profile;
        profile->currentLevel = -1;
        if (!profile->replaying) {
            profile->lastCompletedLevel = g_LevelNumber_006ECBA0;
        }
        return;
    }
    if (g_LevelOutcome_006D3830 != LEVEL_FAILED) {
        return;
    }

    NullStub_004E1150();
    if (g_MenuFrames_00789450 >= 30) {
        if (g_MessageBoxOpen_0075C948 == 0 && Menu_Accept_00548DE0()) {
            LeaveLevel(LEVEL_RESTART);
            Sub_00547650();
        } else if (Menu_Back_00548F30()) {
            cDMAudio_PlayFrontEndSound_004C5540(2, -1.0f);
            void* yes = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "YES", nullptr);
            void* no = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "NO", nullptr);
            void* question = CText_GetText_0056B730(&g_GlobalText_0075FC9C, "UQUIT?", nullptr);
            MessageBox_Ask2_005491F0(question, no, yes, 1, 2, 1);
        }
    }
    if (MessageBox_GetResult_005478B0() == 1) {
        LeaveLevel(LEVEL_QUIT);
        CPlayer_ClearSavedInventory_00598370();
    }
}

// Tangent of an angle scaled by a factor; the angle is given by its own tangent.
static float ScaleViewAngle(float tangent, float scale)
{
    float angle = (float)atan(tangent);
    angle = (float)((double)angle * scale);
    return (float)tan(angle);
}

// Full view angle in degrees for a view window half size.
static float ViewAngleDegrees(float halfSize)
{
    float angle = (float)atan(halfSize);
    double degrees = (double)angle * 180.0 / 3.1415927410125732;
    return (float)(degrees + degrees);
}

// Works out the camera's view window with the global scales and offsets, and the view frustum from it.
// @fn 0x005C34C0 void(s0)
extern "C" void SetupCameraView_005C34C0(Camera_t* camera)
{
    g_ViewWindow_007894C0.x = camera->viewWindow.x;
    g_ViewWindow_007894C0.y = camera->viewWindow.y;
    if (g_MessageScreen_0075CD2C != 1 && g_ViewWindow_007894C0.x > 1.9f) {
        g_ViewWindow_007894C0.x = g_ReferenceWidth_006D32AC;
        g_ViewWindow_007894C0.y = g_ReferenceHeight_006D332C;
    }

    Vec2 window = g_ViewWindow_007894C0;
    if (!g_Unknown_0077E654 && (g_ViewScaleX_007895EC != 1.0f || g_ViewScaleY_007895F0 != 1.0f)) {
        window.x = ScaleViewAngle(window.x, g_ViewScaleX_007895EC);
        window.y = ScaleViewAngle(window.y, g_ViewScaleY_007895F0);
    }
    window.x = g_ViewOffsetX_007895F4 + window.x;
    window.y = g_ViewOffsetY_007895F8 + window.y;
    window.x = window.x / g_ViewScale_00788C4C;
    window.y = window.y / g_ViewScale_00788C4C;
    SetViewWindow_00522BD0(camera, &window);

    ViewFrustum_t* frustum = &g_ViewFrustum_0077D6B0;
    frustum->matrix = &((Frame_t*)camera->frame)->local;
    if (g_MessageScreen_0075CD2C == 1) {
        ViewFrustum_t_Set_00433756(frustum, g_ViewAngleX_0077D6A4, g_ViewAngleY_0077D6A8, 100.0f);
    } else {
        float fovY = ViewAngleDegrees(window.y);
        float fovX = ViewAngleDegrees(window.x);
        ViewFrustum_t_Set_00433756(frustum, fovX, fovY, 100.0f);
    }
    ViewFrustum_t_SetPlanePointers_004D32C0(frustum);
    ViewFrustum_t_UpdatePlanes_004D3740(frustum);
    if (g_MessageScreen_0075CD2C != 1) {
        ViewFrustum_t_UpdateCorners_004D3C30(frustum, &g_ViewSphere_0077D748);
    }
}

// Loads the level's world files (or takes the streamed world) and prepares lights, clip planes and the
// entities' sectors. Returns 0 when a world is missing.
// @fn 0x005C3890 eax()
extern "C" int32_t LoadWorld_005C3890()
{
    World_t* world;
    LoadingScreen_Advance_0053E180();  // "BSP STREAMING IN"
    if (g_IsLevelStreamed_00789461) {
        world = StreamedLevelSectorManager_GetCurrentWorld_00585A00(g_SectorManager_00789464, true);
    } else {
        g_World_0078947C = World_t_LoadWorldFile_00422886(1);
        g_SecondWorld_00789480 = World_t_LoadWorldFile_00422886(3);
        StreamedLevelSector* sector = (StreamedLevelSector*)Mem_Alloc_00580ED0(sizeof(StreamedLevelSector));
        if (sector != nullptr) {
            sector = StreamedLevelSector_StreamedLevelSector_00584DE0(sector);
        }
        g_LevelSector_00789468 = sector;
        World_t* second = g_SecondWorld_00789480 != nullptr ? g_SecondWorld_00789480 : g_World_0078947C;
        StreamedLevelSector_SetWorlds_005850B0(sector, g_World_0078947C, second);
        world = g_World_0078947C;
        World_t_BuildVisibilityMasks_005CC630(world);
    }

    g_AlphaWorld_00789484 = World_t_LoadWorldFile_00422886(2);
    Grid_SetBounds_004E26F0(world);
    LoadingScreen_Advance_0053E180();  // "PREINSTANCE"
    if ((!g_IsLevelStreamed_00789461 && g_World_0078947C == nullptr) || g_AlphaWorld_00789484 == nullptr) {
        return 0;
    }

    g_Unknown_006D4904 = 0;
    World_t_SetCamera_005CC2C0(g_Camera_00789488);
    LoadingScreen_Advance_0053E180();  // "INIT LIGHTS"
    InitWorldLights_005C1620(world);
    NullStub_004E1150();
    LevelSettings_t_ApplyClipPlanes_005C71D0(&g_LevelSettings_00789510);
    LoadingScreen_Advance_0053E180();  // "RE CALC PRE LIGHTS"
    UpdateAllAmbientLight_004EA420();
    LoadingScreen_Advance_0053E180();  // "BUILD ENTITY LISTS"
    AssignEntitySectors_005CF160();
    LoadingScreen_Advance_0053E180();  // "UPDATE WORLD SECTORS FOR STATICS"
    UpdateStaticSectors_004EA4C0();
    g_TransparentEntitiesChanged_006D3838 = true;
    return 1;
}

// Screen position of a point: x and y from 0 to 1 with y upwards, z becomes 1 / depth.
// Returns 0 when the point is outside the clip distances.
// @fn 0x005C3EE0 eax(s0,s1)
extern "C" int32_t WorldToScreen_005C3EE0(const Vec4* point, Vec4* screen)
{
    Camera_t* camera = g_Camera_00789488;
    Matrix matrix = {};
    matrix.m[3][3] = 1.0f;
    float nearClip = camera->nearClip;
    float farClip = camera->farClip;
    Matrix* screenMatrix = GetScreenMatrix_004E2940(camera, &matrix);
    uint32_t screenWidth = (uint32_t)GetScreenWidth_0042EC26();
    uint32_t screenHeight = (uint32_t)GetScreenHeight_005B7840();

    Vec3_TransformBy_00580410(screen, point, screenMatrix);
    if (!(nearClip < screen->z) || !(farClip > screen->z)) {
        return 0;
    }

    float scale = 1.0f / screen->z;
    float width = (float)screenWidth;
    float height = (float)screenHeight;
    screen->x = (float)((double)width * scale * screen->x);
    screen->y = (float)((double)height * scale * screen->y);

    // An offset that is always zero.
    Vec2& offset = AT(Vec2, camera, 0xE8);
    offset.x = 0.0f;
    offset.y = 0.0f;
    screen->x = offset.x + screen->x;
    screen->y = offset.y + screen->y;

    screen->x = screen->x / width;
    screen->y = (float)(1.0 - (double)screen->y / height);
    screen->z = scale;
    return 1;
}

// Pauses the game when asked to, and drops a pause once the player is dead.
// @fn 0x005C4620 void()
extern "C" void UpdatePause_005C4620()
{
    if (g_Unknown_0078FB4C != 0) {
        return;
    }

    CPlayer* player = g_Player_00789490;
    if (g_Paused_0078949C != 0 && player->health <= 0.0f) {
        g_Paused_0078949C = 0;
        g_Unknown_0076E5B3 = false;
        if (g_Unknown_0076E5D8) {
            CallThis<void>(VFUNC(player, 0x58), player, 0);
            g_Unknown_0076E5D8 = false;
        }
        return;
    }

    if (g_MessageScreen_0075CD2C == 1) {
        if (g_InputEnabled_006B17C4 == 0) {
            g_InputEnabled_006B17C4 = 1;
        }
        if (player->health > 0.0f && g_Unknown_0076F4BC) {
            g_Paused_0078949C = 1;
        }
    }
    if (IsPauseRequested_005C37A0()) {
        PauseGame_005C45E0();
    }

    // Never happens in this version: ReturnZero stands for some removed request.
    if (g_Unknown_0075D050 == 0 && ReturnZero_004E08D0() != 0) {
        if (g_Unknown_0075B0F4 == 1) {
            if (g_Paused_0078949C != 0) {
                g_PausedBefore_007895FC = 1;
            } else {
                g_Paused_0078949C = 1;
                g_PausedBefore_007895FC = 0;
            }
        } else if (g_PausedBefore_007895FC == 0) {
            g_Paused_0078949C = 0;
        }
    }
}

// Runs the deleting destructor of an object, if there is one.
template <class T> static void DeleteObject(T*& object)
{
    if (object != nullptr) {
        CallThis<void>(VFUNC(object, 0x0), object, 1);
        object = nullptr;
    }
}

static void FreeVector(PointerVector* vector)
{
    void** memory = vector->begin;
    vector->begin = nullptr;
    vector->end = nullptr;
    vector->capacityEnd = nullptr;
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
    }
}

// Destroys the camera and the streaming managers, forgets worlds and player and empties the render queues.
// @fn 0x005C5A80 void()
extern "C" void Shutdown_005C5A80()
{
    if (g_Camera_00789488 != nullptr) {
        Camera_t_Destroy_005B7FC0(g_Camera_00789488);
        g_Camera_00789488 = nullptr;
    }
    DeleteObject(g_DataStreamManager_0078946C);
    DeleteObject(g_SectorManager_00789464);
    DeleteObject(g_StreamedAnimationManager_00789470);

    g_IsLevelStreamed_00789461 = false;
    g_World_0078947C = nullptr;
    g_AlphaWorld_00789484 = nullptr;
    g_SecondWorld_00789480 = nullptr;
    g_Camera_00789488 = nullptr;
    g_Paused_0078949C = 0;
    g_Player_00789490 = nullptr;

    FreeVector(&g_RenderQueueA_007894C8);
    FreeVector(&g_RenderQueueB_007895BC);
    FreeVector(&g_RenderQueueC_007894E4);
}

// Sets the clip planes and the fog; with weather on, the weather's distances are used.
// The end of the fog comes closer as the density grows.
// @fn 0x005C7220 void(ecx)
extern "C" void LevelSettings_t_ApplyFogAndClip_005C7220(LevelSettings_t* self)
{
    LevelSettings_t_ApplyClipPlanes_005C71D0(self);

    if (self->fogDensity == 0.0f) {
        self->fogDensity = 1.0f;
    }
    if (self->enableWeather != 0) {
        SetRenderState_0060BFC0(kRenderState_FogEnable, 1);
        float fogEnd = g_WeatherFarClip_006D8D38 / self->fogDensity;
        SetFogState_005B7850(g_Camera_00789488, g_WeatherFogStart_006D8D3C, fogEnd, self->fogColour);
    } else if (self->enableFog != 0) {
        SetRenderState_0060BFC0(kRenderState_FogEnable, 1);
        float fogEnd = self->farClip / self->fogDensity;
        SetFogState_005B7850(g_Camera_00789488, self->fogStart, fogEnd, self->fogColour);
    } else {
        SetRenderState_0060BFC0(kRenderState_FogEnable, 0);
    }
}

// Reads the section of one weather type.
// @fn 0x005C7690 void(ecx,s0,s1)
extern "C" void LevelSettings_t_ParseWeather_005C7690(LevelSettings_t* self, int32_t type, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "FARCLIP")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_LiveFarClip_00796238[type]);
        } else if (String_t_Equals_005FDA80(&key, "FOGSTART")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_LiveFogStart_0079621C[type]);
        } else if (String_t_Equals_005FDA80(&key, "SKY")) {
            CIniFileHandler_ReadInt3_0053B590(ini, &g_LiveSkyRed_007961A4[type],
                                              &g_LiveSkyGreen_00796094[type],
                                              &g_LiveSkyBlue_007961F8[type]);
        } else if (String_t_Equals_005FDA80(&key, "CLOUDS")) {
            CIniFileHandler_ReadInt3_0053B590(ini, &g_LiveCloudRed_0079613C[type],
                                              &g_LiveCloudGreen_00796184[type],
                                              &g_LiveCloudBlue_007961DC[type]);
        } else if (String_t_Equals_005FDA80(&key, "AVOID")) {
            g_AvoidWeather_00796050[type] = true;
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads the fog patches; each FOGPATCH line describes an area to fill with them.
// @fn 0x005C77C0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseFogPatches_005C77C0(LevelSettings_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "FOGPATCH")) {
            float f[12];
            int32_t number;
            CIniFileHandler_ReadFloat12Int_0053B670(ini, &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7],
                                                    &f[8], &f[9], &f[10], &f[11], &number);
            CFogPatch_t_AddArea_005E8320(f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11],
                                         number);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads the art filter's radius and colour for indoors and for each kind of weather.
// @fn 0x005C78F0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseArtFilter_005C78F0(LevelSettings_t* self, CIniFileHandler* ini)
{
    static const struct {
        const char* radius;
        const char* colour;
    } kKeys[5] = {
        {"ARTFILTERRAD_INDOORS", "ARTFILTER_INDOORS"}, {"ARTFILTERRAD_CLOUDY", "ARTFILTER_CLOUDY"},
        {"ARTFILTERRAD_RAINY", "ARTFILTER_RAINY"},     {"ARTFILTERRAD_FOGGY", "ARTFILTER_FOGGY"},
        {"ARTFILTERRAD_CLEAR", "ARTFILTER_CLEAR"},
    };

    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        for (int32_t i = 0; i < 5; i++) {
            if (String_t_Equals_005FDA80(&key, kKeys[i].radius)) {
                CIniFileHandler_ReadFloat_0053B260(ini, &g_LiveArtFilterRadius_0075B1D4[i]);
                break;
            }
            if (String_t_Equals_005FDA80(&key, kKeys[i].colour)) {
                CIniFileHandler_ReadInt3_0053B590(ini, &g_LiveArtFilterRed_0075B1E8[i], &g_LiveArtFilterGreen_0075B1FC[i],
                                                  &g_LiveArtFilterBlue_0075B210[i]);
                break;
            }
        }
    }
    String_t_Dtor_005FDB40(&key);
}

static void SetDefaultFilterColour()
{
    g_FilterRed_0075B248 = 40;
    g_FilterGreen_0075B24C = 40;
    g_FilterBlue_0075B250 = 40;
}

// Reads which screen filters are on and their colours. A white or missing FILTER_COLOR becomes dark grey.
// @fn 0x005C7D40 void(ecx,s0)
extern "C" void LevelSettings_t_ParseFilters_005C7D40(LevelSettings_t* self, CIniFileHandler* ini)
{
    bool hasColour = false;
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_ART")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_ArtFilterEnabled_0075B17C);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_DRUG")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_DrugFilterEnabled_0075B258);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_NIGHTVISION")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_NightVisionFilterEnabled_0075B168);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_HIT1")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_Hit1FilterEnabled_0075B268);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_HIT2")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_Hit2FilterEnabled_0075B28C);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_HIT3")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_Hit3FilterEnabled_0075B2BC);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_FILTER_AA")) {
            CIniFileHandler_ReadInt_0053B6D0(ini, &g_AaFilterEnabled_0075B160);
        } else if (String_t_Equals_005FDA80(&key, "FILTER_COLOR")) {
            CIniFileHandler_ReadInt3_0053B590(ini, &g_FilterRed_0075B248, &g_FilterGreen_0075B24C,
                                              &g_FilterBlue_0075B250);
            hasColour = true;
            if (g_FilterRed_0075B248 == 255 && g_FilterGreen_0075B24C == 255 && g_FilterBlue_0075B250 == 255) {
                SetDefaultFilterColour();
            }
        } else if (String_t_Equals_005FDA80(&key, "NIGHTVISION_COLOR")) {
            CIniFileHandler_ReadInt3_0053B590(ini, &g_NightVisionRed_0075B170, &g_NightVisionGreen_0075B174,
                                              &g_NightVisionBlue_0075B178);
        } else if (String_t_Equals_005FDA80(&key, "AA_FILTER_RADIUS")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &g_AaFilterRadius_0075B164);
        }
    }
    if (!hasColour) {
        SetDefaultFilterColour();
    }
    String_t_Dtor_005FDB40(&key);
}

static void ClampAngle(float* angle, float maximum)
{
    if (*angle > maximum) {
        *angle = maximum;
    } else if (*angle < 0.0f) {
        *angle = 0.0f;
    }
}

// Reads the direction of the global light, in degrees, and the skybox flare.
// @fn 0x005C84B0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseGlobalLightDirection_005C84B0(LevelSettings_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    self->lightAzimuth = -1.0f;
    self->lightInclination = -1.0f;
    self->hasLightDirection = false;
    self->enableSkyboxFlare = 0;

    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "AZIMUTH")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->lightAzimuth);
            ClampAngle(&self->lightAzimuth, 360.0f);
        } else if (String_t_Equals_005FDA80(&key, "INCLINATION")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->lightInclination);
            ClampAngle(&self->lightInclination, 90.0f);
        } else if (String_t_Equals_005FDA80(&key, "ENABLE_SKYBOX_FLARE")) {
            CIniFileHandler_ReadBool_0053B2E0(ini, &self->enableSkyboxFlare);
        } else if (String_t_Equals_005FDA80(&key, "SKYBOX_FLARE_DISTANCE")) {
            CIniFileHandler_ReadFloat_0053B260(ini, &self->skyboxFlareDistance);
        }
    }

    if (self->lightAzimuth != -1.0f && self->lightInclination != -1.0f) {
        self->hasLightDirection = true;
    }
    String_t_Dtor_005FDB40(&key);
}

// Reads one class of spotlight and adds it to the light cone settings. Values missing from the file stay
// uninitialised, as in the original.
// @fn 0x005C8EC0 void(ecx,s0)
extern "C" void LevelSettings_t_ParseSpotlightParams_005C8EC0(LevelSettings_t* self, CIniFileHandler* ini)
{
    LightConeConfig_t config;
    float* beam = &AT(float, &config, sizeof(String_t) + 0x10);
    float* flare = beam + 1;  // three values

    String_t_String_t_005FDA60(&config.name);
    String_t key;
    String_t_String_t_005FDDF0(&key, kKeyCapacity);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "SPOT_CLASS")) {
            CIniFileHandler_ReadString_0053B8F0(ini, &config.name);
        } else if (String_t_Equals_005FDA80(&key, "SPOT_COL")) {
            CIniFileHandler_ReadFloat4_0053B640(ini, &config.colour[0], &config.colour[1], &config.colour[2],
                                                &config.colour[3]);
        } else if (String_t_Equals_005FDA80(&key, "SPOT_BEAM")) {
            CIniFileHandler_ReadFloat_0053B260(ini, beam);
        } else if (String_t_Equals_005FDA80(&key, "SPOT_FLARE")) {
            CIniFileHandler_ReadVec3_0053B490(ini, &flare[0], &flare[1], &flare[2]);
        }
    }
    AddLightConeConfig_005FC000(&config);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&config.name);
}

// Default settings, and the three empty effect lists.
// @fn 0x005C9970 eax(ecx)
extern "C" LevelSettings_t* LevelSettings_t_Construct_005C9970(LevelSettings_t* self)
{
    static const int32_t kNumFxLists = 3;

    self->fogDensity = 1.0f;
    self->fogStart = 100.0f;
    self->nearClip = 0.1f;
    self->farClip = 120.0f;
    self->alphaBspDepthOffset = 10.0f;
    self->heliAlertDistance = 25.0f;
    self->enableNoise = 1;
    self->enableRats = 1;
    self->enableRubbish = 1;
    self->enableWeather = 1;
    self->enableClouds = 1;
    self->enableFogPatches = 1;  // enableStars is left alone
    self->enableFog = 1;
    self->enableSfx = 1;
    self->fogType = 0;

    String_t_String_t_005FDA60(&self->baseRampTexture);
    self->baseRampRow = 1;
    String_t_String_t_005FDA60(&self->bookendRampTexture);
    self->bookendRampRow = 1;
    String_t_String_t_005FDA60(&self->hideRampTexture);
    self->hideRampRow = 7;
    self->enableSafezoneCheck = 1;
    self->audioBoostLevel = 0;
    self->headSwap = 0;
    self->scares = 3;
    self->hasLightDirection = false;

    // new PointerVector[3]: the count is kept in front of the elements.
    void* lists = nullptr;
    int32_t* block = (int32_t*)Mem_Alloc_00580ED0(sizeof(int32_t) + kNumFxLists * sizeof(PointerVector));
    if (block != nullptr) {
        *block = kNumFxLists;
        lists = block + 1;
        VectorConstructorIterator_004149D0(lists, sizeof(PointerVector), kNumFxLists,
                                           (void*)VectorConstruct_005C96D0);
    }
    self->fxLists = lists;

    for (int32_t i = 0; i < 4; i++) {
        self->ambient[i] = 255.0f;
        self->fogColour[i] = 255;
    }
    return self;
}

// Makes the sun's light entity at the sky box; its EC_SUNLIGHT type is created if the level has none.
// @fn 0x005CEF20 void(s0)
extern "C" void CreateSunlight_005CEF20(CEntity* sky)
{
    String_t typeName;
    String_t_String_t_005FDE50(&typeName, "EC_SUNLIGHT");
    for (PtrListNode_t* node = g_TypeDataList_00757604.head; node != nullptr; node = node->next) {
        CTypeData* type = (CTypeData*)node->data;
        if (String_t_Equals_005FDA80((String_t*)&type->name, typeName.text)) {
            g_SunlightType_0078B2A0 = type;
            break;
        }
    }

    if (g_SunlightType_0078B2A0 == nullptr) {
        CTypeData* type = (CTypeData*)Mem_Alloc_00580ED0(sizeof(CEntityLightTypeData));
        if (type != nullptr) {
            CTypeData_Constructor_004ED3A0(type, 0x401);
            type->vtable = (void**)vt_CEntityLightTypeData_0065B95C;
            float* values = (float*)((uint8_t*)type + sizeof(CTypeData));
            for (int32_t i = 0; i < 8; i++) {
                values[i] = 0.0f;
            }
        }
        g_SunlightType_0078B2A0 = type;
        String_t_AssignString_005FDD40((String_t*)&type->name, &typeName);
        PtrList_t_PushFront_00556F10(&g_TypeDataList_00757604, g_SunlightType_0078B2A0);
    }

    CEntityLight* light = (CEntityLight*)Mem_Alloc_00580ED0(sizeof(CEntityLight));
    if (light != nullptr) {
        light = CEntityLight_CEntityLight_0052E620(light, g_SunlightType_0078B2A0);
    }
    CEntity_SetName_004E1D10(light, g_SunlightName_006D490C);
    CallThis<void>(VFUNC(light, 0xC), light, sky->clump);
    CEntityLight_SetLightType_0052D810(light, 3);
    light->isRealLight = false;
    CEntityLight_SetConeAngle_0052D100(light, 0.0f);
    CEntityLight_SetRadius_0052D0E0(light, 10.0f);
    Vec4 colour = {1.0f, 0.8f, 0.5f, 1.0f};
    CEntityLight_SetColour_00403201(light, &colour);

    light->flags |= 0x200010;
    light->lensFlareSize = 3.0f;
    light->affectsMask = 3;
    light->affectsMaskDefault = 3;
    light->hasLensFlare = true;
    light->lightFog = false;
    light->lensFlareIntensity = 0x100;
    light->hasSearchlightCone = false;
    light->effectType = 0;
    light->effectTimeLeft = 0;
    light->effectDuration = 0;
    light->flickerOnTime = 0;
    light->flickerOffTime = 0;
    AT(int32_t, light, 0x1D8) = 0;
    light->switchOffAfterDuration = false;
    AT(bool, light, 0x229) = true;
    light->createsCharacterShadows = true;
    light->flags |= 8;
    light->forcedRenderFrame = g_FrameCounter_00697ED4;
    if (light->collisionObject != nullptr) {
        ((CColData*)light->collisionObject)->useBoxTest = 1;
    }

    CallThis<void>(VFUNC(light, 0x40), light, &((Clump_t*)sky->clump)->rootFrame->local);
    CEntityLight_TurnOn_0052D410(light);
    g_SunlightCreated_0078B2A4 = true;
    String_t_Dtor_005FDB40(&typeName);
}
