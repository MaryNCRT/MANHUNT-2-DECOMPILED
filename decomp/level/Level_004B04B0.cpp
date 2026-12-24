// Level set-up and scene rendering helpers: the level name table, the store of streamed entity
// instances, the world lights, and the camera, world and render passes of the scene.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityInstanceStore_t.h"
#include "mh2/classes/CEntityLight.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/EntityInstance_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/Neo_StreamedAnimationManager.h"
#include "mh2/classes/SaveProfile_t.h"
#include "mh2/classes/ScreenSplatPool_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"

typedef char LevelName[0x14];

// What the light functions fill in for a point: the strongest light found so far.
struct LightQuery {
    float point[4];
    Light_t* light;
    float strength;
};
MH2_OFFSET(LightQuery, light, 0x10);
MH2_OFFSET(LightQuery, strength, 0x14);

// An entry of the list RenderTransparentEntities sorts.
struct SortedEntity {
    CEntity* entity;
    float distanceSquared;
};

enum {
    kMaxLevelIndex = 0x7F,
    kNumStoryLevels = 20,
    kLastStoryLevel = 18,
    kBonusLevel = 19,
    kMaxStoredInstances = 0x80,
    kCheatComicalWeapons = 0x20,  // (?)
    kActionPause = 0x18,
};

enum RenderState {
    kState_DepthWrite = 8,
    kState_SourceBlend = 10,
    kState_DestBlend = 11,
    kState_AlphaBlend = 12,
    kState_AlphaTest = 14,
    kState_AlphaFunction = 15,
    kState_AlphaReference = 18,
    kState_DepthOffset = 32,
    kState_CullMode = 41,
};

enum LevelNameType { kLevelName_I = 0, kLevelName_Normal = 1, kLevelName_O = 2 };

static const uint32_t kEntityForcedRender = 0x10;
static const uint32_t kEntityRemovedOrForced = 0x11;
static const uint32_t kLightAffectsAll = 3;
static const float kWidescreenAspect = 16.0f / 9.0f;

extern "C" {
// Levels
extern int32_t g_LevelNumber_006ECBA0;
extern int32_t g_NumLevels_006EC99C;
extern LevelName g_LevelFolders_006EB580[];
extern LevelName g_LevelNames_006EBF90[];
extern char g_CurrentLevelName_00694A30[];
extern int32_t g_Unknown_006944AC;
extern bool g_RestartLevelRequested_006EC995;
extern const char* g_LevelsPath_007595E4;
extern void* g_FollowCamera_00789808;
extern uint8_t* g_LevelDataArray_0078980C;  // new[] array, its count 4 bytes before
extern int32_t g_LevelDataCount_00789810;
extern int32_t g_Unknown_00789814;
extern CEntityInstanceStore_t g_EntityInstanceStore_00758870;
extern int32_t g_InstFileLoaded_00757584;
// Lights
extern Light_t* g_WorldLight_00788BE8;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_ExtraWorldLight_00788BF0;
extern Light_t* g_WorldLight_00788BF4;
extern bool g_ExtraWorldLightAdded_00788BF8;
extern CEntityLight* g_NearLights_00759108[];
extern uint32_t g_NumNearLights_0075915C;
// Scene
extern CPlayer* g_Player_00789490;
extern SaveProfile_t* g_SaveProfile_007604B0;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming
extern DataStreamManager* g_DataStreamManager_0078946C;
extern Neo_StreamedAnimationManager* g_StreamedAnimationManager_00789470;
extern int32_t g_RenderCount_00789478;
extern World_t* g_World_0078947C;
extern World_t* g_SecondWorld_00789480;
extern World_t* g_AlphaWorld_00789484;
extern Camera_t* g_Camera_00789488;
extern int32_t g_GraphLoaded_0078948C;
extern int32_t g_RenderPass_00789498;
extern uint32_t g_FadeAlpha_007894B0;
extern LevelSettings_t g_LevelSettings_00789510;
extern int32_t g_FrameCounter_00697ED4;  // (?)
extern Camera_t* g_FrontendCamera_0075B6F0;
extern int32_t g_GameState_006D3834;  // LoadLevel stores GetLevelNameType's result here
extern int32_t g_AlphaReference_006D3848;
extern ScreenSplatPool_t g_ScreenSplatPool_0077D788;
extern float g_ViewScale_00788C4C;
extern int32_t g_Unknown_00788C40;
// Pausing
extern int32_t g_Unknown_0075B7D4;
extern int32_t g_Unknown_0075C764;
extern int32_t g_MessageScreen_0075CD2C;
extern int32_t g_MessageBoxOpen_0075C948;
extern bool g_Unknown_0076F4BC;
extern int32_t g_ActiveCheats_0076BE40;
// View window
extern int32_t g_ScreenWidth_0079BF3C;
extern int32_t g_ScreenHeight_0079BF40;
extern float g_ReferenceWidth_006D32AC;
extern float g_ReferenceHeight_006D332C;
extern float g_GameViewOffsetX_00789458;
extern float g_GameViewOffsetY_0078945C;
extern float g_GameViewScaleX_007894E0;
extern float g_GameViewScaleY_006D382C;
extern bool g_IsFullView_00789460;
extern float g_ViewScaleX_007895EC;
extern float g_ViewScaleY_007895F0;
extern float g_ViewOffsetX_007895F4;
extern float g_ViewOffsetY_007895F8;

void Clock_t_Start_004B1820();
void Clock_t_ResetFrameCounters_007D2A70();
// @abi 0x00598210 void(ecx)
void CPlayer_SaveInventory_00598210(CPlayer* self);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
void String_t_Truncate_005FDC70(String_t* self, int32_t maxLength);
void String_t_ToUpper_005FDBD0(String_t* self);
void Mem_Free_00580EF0(void* memory);
word_t Mem_Alloc_00580ED0(word_t size);
// @abi 0x00523DF0 eax(ecx,s0)
word_t CEntityInstanceStore_t_SpawnByName_00523DF0(CEntityInstanceStore_t* self, const char* name);
// @abi 0x0056A4C0 al(s0)
uint8_t IsLevelUnlocked_0056A4C0(int32_t level);
uint8_t IsLevelCompleted_0056A4A0(word_t level);
void DisableCheats_0056F080();
// @abi 0x005C0E90 eax(s0,s1)
Light_t* Light_t_AccumulateAtPointSafe_005C0E90(Light_t* light, void* query);
// @abi 0x005C0CB0 eax(s0,s1)
Light_t* Light_t_AccumulateAtPoint_005C0CB0(Light_t* light, void* query);
// @abi 0x005CF800 void(ecx,s0)
void World_t_AddLight_005CF800(World_t* self, Light_t* light);
// @abi 0x005CF530 void(ecx,s0)
void World_t_RemoveLight_005CF530(World_t* self, Light_t* light);
// @abi 0x005B8B20 eax()
Camera_t* Camera_t_CreateWithFrame_005B8B20();
void* StreamedLevelSectorManager_GetCurrentWorld_00585A00(StreamedLevelSectorManager* self, bool second);
// @abi 0x00585BC0 eax(ecx,s0)
StreamedLevelSector* StreamedLevelSectorManager_GetReadySector_00585BC0(StreamedLevelSectorManager* self, int32_t sector);
// @abi 0x00585B90 eax(ecx,s0)
StreamedLevelSector* StreamedLevelSectorManager_GetSectorAtPoint_00585B90(StreamedLevelSectorManager* self, const Vec3* point);
// @abi 0x00419650 void(s0:b)
void Graph_Term_00419650(bool a1);
// @abi 0x004189D0 al(s0,s1:b)
bool Graph_Load_004189D0(const char* name, bool a2);
// @abi 0x00598760 void(ecx,s0)
void CPlayer_Render_00598760(CPlayer* self, int32_t a1);
// @abi 0x004EA510 void(s0:b)
void SetAllForcedRender_004EA510(bool forced);
int32_t IsScopeOverlayActive_00598150();
// @abi 0x005B80D0 eax(ecx,s0)
word_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t a1);
// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, word_t value);
void LevelSettings_t_ApplyClipPlanes_005C71D0(LevelSettings_t* self);
// @abi 0x005CF9B0 void(ecx,s0)
void World_t_Render_005CF9B0(World_t* self, int32_t a1);
void World_t_ClearCamera_005CC2E0(word_t camera);
// @abi 0x005CC2C0 void(s0)
void World_t_SetCamera_005CC2C0(Camera_t* camera);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t end);
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue,
                               int32_t alpha, void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
void NullStub_004E1150();
void ClearCurrentCamera_005B7720();
void Camera_t_EndScene_005B7700();
// @abi 0x00607030 void()
void CVideo_t_EndFrame_00607030();
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t a2);
// @abi 0x005B73E0 void(ecx)
void ScreenSplatPool_t_Reset_005B73E0(ScreenSplatPool_t* self);
// @abi 0x00404BFC eax()
int32_t SaveProfile_t_GetWidescreen_00404BFC();
// @abi 0x00584D40 eax(ecx)
DataStreamManager* DataStreamManager_DataStreamManager_00584D40(DataStreamManager* self);
// @abi 0x00586190 eax(ecx)
Neo_StreamedAnimationManager* StreamedAnimationManager_StreamedAnimationManager_00586190(Neo_StreamedAnimationManager* self);
// @abi 0x005863C0 void(ecx)
void StreamedAnimationManager_Init_005863C0(Neo_StreamedAnimationManager* self);
void* StreamedLevelSectorManager_StreamedLevelSectorManager_00585700(StreamedLevelSectorManager* self);
// @abi 0x00584610 void(ecx)
void DataStreamManager_AllocBuffer_00584610(DataStreamManager* self);
// @abi 0x005CC250 void(s0)
void World_t_LoadLevelTextures_005CC250(int32_t scene);
// @abi 0x005C3890 eax()
int32_t LoadWorld_005C3890();
}

// Returns the end of the source, past its terminator.
static const char* CopyLevelName(char* out, const char* name)
{
    char c;
    do {
        c = *name++;
        *out++ = c;
    } while (c != '\0');
    return name;
}

static EntityInstance_t* StoredInstances(CEntityInstanceStore_t* store)
{
    return store->entries;
}

static EntityInstance_t* FindStoredInstance(int32_t instanceIndex)
{
    CEntityInstanceStore_t* store = &g_EntityInstanceStore_00758870;
    for (int32_t i = 0; i != store->count; i++) {
        EntityInstance_t* entry = &StoredInstances(store)[i];
        if (entry->instanceIndex == instanceIndex) {
            return entry;
        }
    }
    return nullptr;
}

// Makes a level the current one after saving the player's inventory, and asks for a level restart.
// @fn 0x004B04B0 void(s0)
extern "C" void SetNextLevel_004B04B0(int32_t level)
{
    Clock_t_Start_004B1820();
    Clock_t_ResetFrameCounters_007D2A70();
    CPlayer_SaveInventory_00598210(g_Player_00789490);
    g_LevelNumber_006ECBA0 = level;
    g_Unknown_006944AC = -1;
    CopyLevelName(g_CurrentLevelName_00694A30, g_LevelNames_006EBF90[level]);
    g_RestartLevelRequested_006EC995 = true;
}

// The value left in eax is the end of the copied name; no caller uses it.
// @fn 0x004B0510 eax(s0)
extern "C" const char* SetCurrentLevelName_004B0510(int32_t level)
{
    if (level > kMaxLevelIndex) {
        level = kMaxLevelIndex;
    }
    g_LevelNumber_006ECBA0 = level;
    return CopyLevelName(g_CurrentLevelName_00694A30, g_LevelNames_006EBF90[level]);
}

// The first 8 letters of the current level's folder name, in capitals.
// @fn 0x007D2790 eax(s0)
extern "C" String_t* GetLevelShortName_007D2790(String_t* result)
{
    String_t_String_t_005FDE50(result, g_LevelFolders_006EB580[g_LevelNumber_006ECBA0]);
    String_t_Truncate_005FDC70(result, 8);
    String_t_ToUpper_005FDBD0(result);
    return result;
}

// Returns -1 when there is no level of that name.
// @fn 0x004CFA50 eax(s0)
extern "C" int32_t FindLevelIndexByName_004CFA50(const char* name)
{
    for (int32_t i = 0; i < g_NumLevels_006EC99C; i++) {
        if (_stricmp(name, g_LevelNames_006EBF90[i]) == 0) {
            return i;
        }
    }
    return -1;
}

// @fn 0x005CB230 void()
extern "C" void FreeLevelData_005CB230()
{
    Mem_Free_00580EF0(g_FollowCamera_00789808);
    if (g_LevelDataArray_0078980C != nullptr) {
        Mem_Free_00580EF0(g_LevelDataArray_0078980C - 4);
    }
    g_FollowCamera_00789808 = nullptr;
    g_LevelDataArray_0078980C = nullptr;
    g_LevelDataCount_00789810 = 0;
    g_Unknown_00789814 = 0;
}

// Replaces the data with a copy of the other instance's; an empty one resets it.
// @fn 0x00523AF0 eax(ecx,s0)
extern "C" EntityInstance_t* EntityInstance_t_operatorAssign_00523AF0(EntityInstance_t* self, const EntityInstance_t* other)
{
    Mem_Free_00580EF0(self->data);
    if (other->size != 0) {
        self->data = (void*)Mem_Alloc_00580ED0(other->size);
        self->size = other->size;
        memcpy(self->data, other->data, other->size);
        self->instanceIndex = other->instanceIndex;
        self->convertAxes = other->convertAxes;
    } else {
        self->data = nullptr;
        self->size = 0;
        self->instanceIndex = -1;
        self->convertAxes = false;
    }
    return self;
}

// Finds the rotation in the stored record: two names, each padded to 4 bytes with its
// terminator, then the position, then the rotation.
// @fn 0x00523B60 eax(ecx)
extern "C" Quat* EntityInstance_t_GetRotation_00523B60(EntityInstance_t* self)
{
    char* p = (char*)self->data;
    int32_t length = 0;
    while (*p != '\0') {
        p++;
        length++;
    }
    int32_t misaligned = (length + 1) % 4;
    if (misaligned != 0) {
        p += 4 - misaligned;
    }
    p++;

    // The second name is read up to 256 characters.
    length = 0;
    while (length < 0x100 && *p++ != '\0') {
        length++;
    }
    misaligned = (length + 1) % 4;
    if (misaligned != 0) {
        p += 4 - misaligned;
    }
    return (Quat*)(p + sizeof(Vec3));
}

// @fn 0x00523C00 void(ecx)
extern "C" void CEntityInstanceStore_t_Clear_00523C00(CEntityInstanceStore_t* self)
{
    while (self->count != 0) {
        self->count--;
        EntityInstance_t* entry = &StoredInstances(self)[self->count];
        Mem_Free_00580EF0(entry->data);
        entry->data = nullptr;
        entry->size = 0;
        entry->instanceIndex = -1;
        entry->convertAxes = false;
        Mem_Free_00580EF0(nullptr);  // assignment from an empty instance, then its destructor
    }
}

// Adds a copy of an instance record to the store. Returns false when the store is full.
// @fn 0x00523C50 al(s0,s1)
extern "C" bool StoreInstance_00523C50(const void* record, uint32_t size)
{
    EntityInstance_t instance;
    instance.data = (void*)Mem_Alloc_00580ED0(size);
    instance.size = size;
    instance.instanceIndex = -1;
    instance.convertAxes = g_InstFileLoaded_00757584 != 0;
    memcpy(instance.data, record, size);

    CEntityInstanceStore_t* store = &g_EntityInstanceStore_00758870;
    bool stored = false;
    if (store->count != kMaxStoredInstances) {
        EntityInstance_t* entry = &StoredInstances(store)[store->count];
        store->count++;
        EntityInstance_t_operatorAssign_00523AF0(entry, &instance);
        stored = true;
    }
    Mem_Free_00580EF0(instance.data);
    return stored;
}

// Gives the instance stored last its index, unless it has one.
// @fn 0x00523CF0 void(s0)
extern "C" void SetLastInstanceId_00523CF0(int32_t instanceIndex)
{
    CEntityInstanceStore_t* store = &g_EntityInstanceStore_00758870;
    EntityInstance_t* last = &StoredInstances(store)[store->count - 1];
    if (last->instanceIndex == -1) {
        last->instanceIndex = instanceIndex;
    }
}

// @fn 0x00523D10 al(s0)
extern "C" bool IsStored_00523D10(int32_t instanceIndex)
{
    return FindStoredInstance(instanceIndex) != nullptr;
}

// Copies a stored record to the cursor, moves the cursor past it and notes its size.
// The original does not check that the instance was found.
// @fn 0x00523D60 void(s0,s1,s2)
extern "C" void CopyInstance_00523D60(uint8_t** cursor, uint32_t* sizes, int32_t instanceIndex)
{
    EntityInstance_t* entry = FindStoredInstance(instanceIndex);
    memcpy(*cursor, entry->data, entry->size);
    if (entry->convertAxes) {
        const Quat* rotation = EntityInstance_t_GetRotation_00523B60(entry);
        Quat* converted = (Quat*)(*cursor + ((const uint8_t*)rotation - (const uint8_t*)entry->data));
        converted->x = -rotation->x;
        converted->y = -rotation->z;
        converted->z = rotation->y;
        converted->w = rotation->w;
    }
    *cursor += entry->size;
    sizes[instanceIndex] = entry->size;
}

// @fn 0x00523F90 eax(s0)
extern "C" word_t SpawnStoredEntity_00523F90(const char* name)
{
    return CEntityInstanceStore_t_SpawnByName_00523DF0(&g_EntityInstanceStore_00758870, name);
}

// The later of the last completed level and the last one unlocked without a gap; the bonus level
// follows the last story level when it is unlocked but not completed.
// @fn 0x00547590 eax()
extern "C" int32_t GetHighestPlayableLevel_00547590()
{
    int32_t highest = g_SaveProfile_007604B0->lastCompletedLevel;
    if (highest != -1) {
        int32_t lastUnlocked = -1000;  // stays when every level is unlocked
        for (int32_t level = 0; level < kNumStoryLevels; level++) {
            if (!IsLevelUnlocked_0056A4C0(level)) {
                lastUnlocked = level - 1;
                break;
            }
        }
        if (lastUnlocked > highest) {
            highest = lastUnlocked;
        }
    }
    if (highest == kLastStoryLevel && IsLevelUnlocked_0056A4C0(kBonusLevel) == 1 && !IsLevelCompleted_0056A4A0(kBonusLevel)) {
        return highest + 1;
    }
    return highest;
}

// Finds the light that shines strongest on a point. Returns whether there is one.
// @fn 0x005C0EB0 eax(s0,s1,s2)
extern "C" int32_t GetStrongestLightAt_005C0EB0(LightQuery* query, const Vec4* point, float /*unused*/)
{
    query->point[0] = point->x;
    query->point[1] = point->y;
    query->point[2] = point->z;
    float w = point->w;  // read before the light is cleared
    query->light = nullptr;
    query->point[3] = w;
    query->strength = 0.0f;
    Light_t_AccumulateAtPointSafe_005C0E90(g_WorldLight_00788BE8, query);
    Light_t_AccumulateAtPointSafe_005C0E90(g_WorldLight_00788BF4, query);
    Light_t_AccumulateAtPointSafe_005C0E90(g_EntityLight_00788BEC, query);
    for (uint32_t i = 0; i < g_NumNearLights_0075915C; i++) {
        Light_t_AccumulateAtPoint_005C0CB0((Light_t*)g_NearLights_00759108[i]->light, query);
    }
    return query->light != nullptr;
}

// @fn 0x005C1120 st0(s0,s1)
extern "C" float GetLightLevelAt_005C1120(const Vec4* point, float a2)
{
    LightQuery query;
    query.point[0] = 0.0f;
    query.point[1] = 0.0f;
    query.point[2] = 0.0f;
    query.point[3] = 0.0f;
    GetStrongestLightAt_005C0EB0(&query, point, a2);
    return query.strength;
}

// @fn 0x005C1510 void(s0)
extern "C" void AddWorldLights_005C1510(World_t* world)
{
    World_t_AddLight_005CF800(world, g_WorldLight_00788BE8);
    World_t_AddLight_005CF800(world, g_WorldLight_00788BF4);
    World_t_AddLight_005CF800(world, g_EntityLight_00788BEC);
    if (g_ExtraWorldLightAdded_00788BF8) {
        World_t_AddLight_005CF800(world, g_ExtraWorldLight_00788BF0);
    }
}

// @fn 0x005C1580 void()
extern "C" void RemoveExtraWorldLight_005C1580()
{
    Light_t* light = g_ExtraWorldLight_00788BF0;
    g_ExtraWorldLightAdded_00788BF8 = false;
    if (light->world != nullptr) {
        World_t_RemoveLight_005CF530(light->world, light);
    }
}

// Makes a camera that sees from 0.1 to 250 metres. The original also passes the application's
// width and height and a 1, which the callee never reads.
// @fn 0x005C2E80 eax()
extern "C" Camera_t* CreateCamera_005C2E80()
{
    Camera_t* camera = Camera_t_CreateWithFrame_005B8B20();
    if (camera == nullptr) {
        return nullptr;
    }
    camera->farClip = 250.0f;
    camera->nearClip = 0.1f;
    return camera;
}

// The world to use now: true asks for the main one, false for the second one (the main one again if
// a level that is not streamed has none). A sector keeps its main world in the field secondWorld:
// StreamedLevelSector_SetWorlds (005850B0) puts g_World there and g_SecondWorld in firstWorld.
// @fn 0x005C31C0 eax(s0:b)
extern "C" World_t* GetWorld_005C31C0(bool mainWorld)
{
    if (g_IsLevelStreamed_00789461) {
        return (World_t*)StreamedLevelSectorManager_GetCurrentWorld_00585A00(g_SectorManager_00789464, mainWorld);
    }
    if (!mainWorld && g_SecondWorld_00789480 != nullptr) {
        return g_SecondWorld_00789480;
    }
    return g_World_0078947C;
}

// Cheats only work in levels completed before, except one that always does.
// @fn 0x0056F180 void()
extern "C" void DisableCheatsInNewLevel_0056F180()
{
    if (g_ActiveCheats_0076BE40 != kCheatComicalWeapons && !IsLevelCompleted_0056A4A0(g_LevelNumber_006ECBA0)) {
        DisableCheats_0056F080();
    }
}

// Tells apart five-letter level names ending in I or O.
// @fn 0x005C3200 eax(s0)
extern "C" int32_t GetLevelNameType_005C3200(const char* name)
{
    if (strlen(name) == 5) {
        char last = name[4];
        if (last == 'I' || last == 'i') {
            return kLevelName_I;
        }
        if (last == 'O' || last == 'o') {
            return kLevelName_O;
        }
    }
    return kLevelName_Normal;
}

// Loads the AI navigation graph, freeing the old one first.
// @fn 0x005C3250 eax(s0,s1:b)
extern "C" int32_t LoadGraph_005C3250(const char* name, bool a2)
{
    if (g_GraphLoaded_0078948C != 0) {
        Graph_Term_00419650(a2);
    }
    return Graph_Load_004189D0(name, a2);
}

// qsort callback: farthest first.
// @fn 0x005C3280 eax(s0,s1)
extern "C" int CompareDistance_005C3280(const void* a, const void* b)
{
    const SortedEntity* first = (const SortedEntity*)a;
    const SortedEntity* second = (const SortedEntity*)b;
    if (second->distanceSquared < first->distanceSquared) {
        return -1;
    }
    if (second->distanceSquared > first->distanceSquared) {
        return 1;
    }
    return 0;
}

// Draws the player with the entity light switched on for everything.
// @fn 0x005C32C0 void()
extern "C" void RenderPlayer_005C32C0()
{
    CPlayer* player = g_Player_00789490;
    g_EntityLight_00788BEC->flags |= kLightAffectsAll;
    if ((player->flags & kEntityRemovedOrForced) != 0) {
        CallThis<void>(VFUNC(player, 0x34), player);
        CPlayer_Render_00598760(player, 1);
    }
    g_EntityLight_00788BEC->flags &= ~kLightAffectsAll;
}

// Starts drawing the scene. The player is not drawn while looking through a scope.
// @fn 0x005C3300 void(s0)
extern "C" void BeginRender_005C3300(Camera_t* camera)
{
    g_RenderCount_00789478++;
    SetAllForcedRender_004EA510(false);
    if (IsScopeOverlayActive_00598150()) {
        g_Player_00789490->flags &= ~kEntityForcedRender;
    } else {
        CPlayer* player = g_Player_00789490;
        player->flags |= kEntityForcedRender;
        player->forcedRenderFrame = g_FrameCounter_00697ED4;
    }
    Camera_t_BeginScene_005B80D0(camera, 1);
    SetRenderState_0060BFC0(kState_CullMode, 2);
    SetRenderState_0060BFC0(kState_DepthWrite, 1);
    LevelSettings_t_ApplyClipPlanes_005C71D0(&g_LevelSettings_00789510);
}

// @fn 0x00435616 void(s0)
extern "C" void RenderWorld_00435616(Camera_t* /*camera, unused*/)
{
    if (g_World_0078947C != nullptr) {
        World_t_Render_005CF9B0(g_World_0078947C, 3);
    }
}

// Draws the see-through part of the level, pulled towards the camera by the level's depth offset.
// @fn 0x005C3390 void(s0)
extern "C" void RenderAlphaWorld_005C3390(Camera_t* camera)
{
    if (g_AlphaWorld_00789484 == nullptr) {
        return;
    }
    if (g_World_0078947C == nullptr) {
        // The result only served as the unused self of the camera calls below.
        StreamedLevelSectorManager_GetCurrentWorld_00585A00(g_SectorManager_00789464, true);
    }
    World_t_ClearCamera_005CC2E0((word_t)camera);
    World_t_SetCamera_005CC2C0(camera);
    SetRenderState_0060BFC0(kState_SourceBlend, 5);  // source alpha
    SetRenderState_0060BFC0(kState_DestBlend, 6);    // inverse source alpha
    // The state takes the bits of a float.
    SetRenderState_0060BFC0(kState_DepthOffset, AT(uint32_t, &g_LevelSettings_00789510.alphaBspDepthOffset, 0));
    World_t_Render_005CF9B0(g_AlphaWorld_00789484, 3);
    SetRenderState_0060BFC0(kState_DepthOffset, 0);  // 0.0f
    World_t_ClearCamera_005CC2E0((word_t)camera);
    World_t_SetCamera_005CC2C0(camera);
}

// Fills both back buffers with black, half see-through unless the level's name ends in I or O.
// @fn 0x005C3700 void()
extern "C" void ClearScreens_005C3700()
{
    Camera_t* camera = g_FrontendCamera_0075B6F0;
    int32_t alpha = g_GameState_006D3834 == kLevelName_Normal ? 0x80 : 0xFF;
    for (int32_t i = 0; i < 2; i++) {
        void* device = GetD3DDevice_00404010();
        CallStd<int32_t>(VFUNC(device, 0xA4), device);  // BeginScene
        Camera_t_BeginScene_005B80D0(camera, 1);
        Begin2D_0060B610(0);
        CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, alpha, nullptr, false, 0, 0);
        Begin2D_0060B610(1);
        NullStub_004E1150();
        ClearCurrentCamera_005B7720();
        if (i == 0) {
            Camera_t_EndScene_005B7700();
        }
        CVideo_t_EndFrame_00607030();
    }
}

// Whether the pause button is pressed and nothing on screen forbids pausing.
// @fn 0x005C37A0 eax()
extern "C" int32_t IsPauseRequested_005C37A0()
{
    return g_Unknown_0075B7D4 == 0 && IsActionActive_004040A2(kActionPause, 0) != 0 && g_Unknown_0075C764 == 0 &&
           g_MessageScreen_0075CD2C == 0 && g_Player_00789490->health > 0.0f && g_MessageBoxOpen_0075C948 == 0 &&
           g_Unknown_0076F4BC;
}

// Sets the render states of a pass: 0 and 1 solid, 2 alpha-tested, 3 blended. Always returns true.
// @fn 0x005C3800 al(s0)
extern "C" bool SetRenderPass_005C3800(int32_t pass)
{
    g_RenderPass_00789498 = pass;
    switch (pass) {
    case 0:
    case 1:
        SetRenderState_0060BFC0(kState_DepthWrite, 1);
        SetRenderState_0060BFC0(kState_AlphaBlend, 0);
        SetRenderState_0060BFC0(kState_AlphaTest, 0);
        break;
    case 2:
        SetRenderState_0060BFC0(kState_DepthWrite, 1);
        SetRenderState_0060BFC0(kState_AlphaBlend, 0);
        SetRenderState_0060BFC0(kState_AlphaTest, 1);
        SetRenderState_0060BFC0(kState_AlphaReference, g_AlphaReference_006D3848);
        SetRenderState_0060BFC0(kState_AlphaFunction, 7);
        break;
    case 3:
        SetRenderState_0060BFC0(kState_DepthWrite, 0);
        SetRenderState_0060BFC0(kState_AlphaBlend, 1);
        SetRenderState_0060BFC0(kState_AlphaTest, 0);
        break;
    }
    return true;
}

// Darkens the screen by the current fade amount.
// @fn 0x005C3A10 void()
extern "C" void DrawFade_005C3A10()
{
    if (g_FadeAlpha_007894B0 == 0) {
        return;
    }
    Begin2D_0060B610(0);
    uint32_t alpha = g_FadeAlpha_007894B0;
    if (alpha > 0xFF) {
        alpha = 0xFF;
    }
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, alpha, nullptr, false, 0, 0);
    Begin2D_0060B610(1);
}

// How much wider the screen is than the reference shape; screens wider than 16:9 count as 16:9.
static float GetRelativeAspect()
{
    float aspect = (float)((double)g_ScreenWidth_0079BF3C / g_ScreenHeight_0079BF40);
    if (!(aspect < kWidescreenAspect)) {
        aspect = kWidescreenAspect;
    }
    float referenceAspect = g_ReferenceWidth_006D32AC / g_ReferenceHeight_006D332C;
    return aspect / referenceAspect;
}

// @fn 0x005C3A70 void()
extern "C" void SetGameViewWindow_005C3A70()
{
    g_ViewOffsetX_007895F4 = g_GameViewOffsetX_00789458;
    g_ViewOffsetY_007895F8 = g_GameViewOffsetY_0078945C;
    float scaleX = g_GameViewScaleX_007894E0;
    float scaleY = g_GameViewScaleY_006D382C;
    float relativeAspect = GetRelativeAspect();
    g_IsFullView_00789460 = false;
    if (relativeAspect > 1.0f) {
        g_ViewScaleX_007895EC = relativeAspect * scaleX;
        g_ViewScaleY_007895F0 = scaleY;
    } else {
        g_ViewScaleX_007895EC = scaleX;
        g_ViewScaleY_007895F0 = scaleY / relativeAspect;
    }
}

// @fn 0x005C3B30 void()
extern "C" void SetFullViewWindow_005C3B30()
{
    g_ViewOffsetX_007895F4 = 0.0f;
    g_ViewOffsetY_007895F8 = 0.0f;
    g_ViewScaleX_007895EC = 1.0f;
    g_ViewScaleY_007895F0 = 1.0f;
    float relativeAspect = GetRelativeAspect();
    g_IsFullView_00789460 = true;
    if (relativeAspect > 1.0f) {
        g_ViewScaleX_007895EC = relativeAspect;
    } else {
        g_ViewScaleY_007895F0 = 1.0f / relativeAspect;
    }
}

// @fn 0x005C3BE0 eax(s0)
extern "C" StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sector)
{
    if (g_IsLevelStreamed_00789461) {
        return StreamedLevelSectorManager_GetReadySector_00585BC0(g_SectorManager_00789464, sector);
    }
    return g_LevelSector_00789468;
}

// Like GetWorldSectorData, for the sector around a point.
// @fn 0x005C3C00 eax(s0)
extern "C" StreamedLevelSector* GetWorldSectorDataAlt_005C3C00(const Vec3* point)
{
    if (g_IsLevelStreamed_00789461) {
        return StreamedLevelSectorManager_GetSectorAtPoint_00585B90(g_SectorManager_00789464, point);
    }
    return g_LevelSector_00789468;
}

// Writes the current level's folder path and returns its length.
// @fn 0x005C3C20 eax(s0,s1)
extern "C" int32_t BuildLevelPath_005C3C20(char* out, int32_t size)
{
    return _snprintf(out, size, "%s%s/", g_LevelsPath_007595E4, g_LevelFolders_006EB580[g_LevelNumber_006ECBA0]);
}

// @fn 0x005C3C50 void(s0,s1,s2)
extern "C" void BuildLevelFilePath_005C3C50(char* out, int32_t size, const char* fileName)
{
    int32_t length = BuildLevelPath_005C3C20(out, size);
    _snprintf(out + length, size - length, "%s", fileName);
}

// @fn 0x005C3CB0 void()
extern "C" void CreateSceneCamera_005C3CB0()
{
    g_Camera_00789488 = CreateCamera_005C2E80();
    ScreenSplatPool_t_Reset_005B73E0(&g_ScreenSplatPool_0077D788);
    g_ViewScale_00788C4C = 1.0f;
    g_Unknown_00788C40 = 0;
    if (SaveProfile_t_GetWidescreen_00404BFC() == 0) {
        SetGameViewWindow_005C3A70();
    }
    if (SaveProfile_t_GetWidescreen_00404BFC() == 1) {
        SetFullViewWindow_005C3B30();
    }
}

// Creates the streaming managers and loads the level's world. Returns whether that worked.
// @fn 0x005C3D00 eax()
extern "C" int32_t CreateWorld_005C3D00()
{
    DataStreamManager* streams = (DataStreamManager*)Mem_Alloc_00580ED0(sizeof(DataStreamManager));
    if (streams != nullptr) {
        streams = DataStreamManager_DataStreamManager_00584D40(streams);
    }
    g_DataStreamManager_0078946C = streams;

    Neo_StreamedAnimationManager* animations =
        (Neo_StreamedAnimationManager*)Mem_Alloc_00580ED0(sizeof(Neo_StreamedAnimationManager));
    if (animations != nullptr) {
        animations = StreamedAnimationManager_StreamedAnimationManager_00586190(animations);
    }
    g_StreamedAnimationManager_00789470 = animations;
    StreamedAnimationManager_Init_005863C0(animations);

    StreamedLevelSectorManager* sectors = (StreamedLevelSectorManager*)Mem_Alloc_00580ED0(sizeof(StreamedLevelSectorManager));
    if (sectors != nullptr) {
        sectors = (StreamedLevelSectorManager*)StreamedLevelSectorManager_StreamedLevelSectorManager_00585700(sectors);
    }
    g_SectorManager_00789464 = sectors;

    if (!g_IsLevelStreamed_00789461) {
        DataStreamManager_AllocBuffer_00584610(g_DataStreamManager_0078946C);
        World_t_LoadLevelTextures_005CC250(1);
    }
    return LoadWorld_005C3890() != 0;
}
