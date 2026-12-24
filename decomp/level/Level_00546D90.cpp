// The level list file (LEVELS.txt), the lights and the light level of the world, the free debug
// camera, and the per-frame update and entity drawing of a level.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/AISystem_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/DataStreamManager.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GameApp.h"
#include "mh2/classes/InputState_t.h"
#include "mh2/classes/KeyEvent_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/LinkedListNode_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/ViewFrustum_t.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cDMAudio.h"

// MSVC std::vector, its checked iterator, and std::string.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

struct EntityIterator {
    void* container;
    CEntity** position;
};

struct StdString {
    uint32_t allocator;
    union Text {
        char inPlace[16];
        char* heap;  // used when capacity is 16 or more
    } text;
    uint32_t length;
    uint32_t capacity;
};
MH2_SIZE(StdString, 0x1C);

struct LevelName {
    char text[20];
};
MH2_SIZE(LevelName, 0x14);

// How the world of one level lies on its map picture of 512 x 512 pixels.
struct LevelMap {
    int32_t unk_0;
    float worldX1, worldZ1, worldX2, worldZ2;
    float mapX1, mapY1, mapX2, mapY2;  // pixels
};
MH2_SIZE(LevelMap, 0x24);

// What ColResult_t::entity points to after a hit on the world.
struct WorldTriangleHit {
    uint8_t unk_0[0x10];
    int32_t index;  // in the sector's triangles
};

enum LevelOutcome {
    LEVEL_COMPLETED = 1,
    LEVEL_QUIT = 3,
    LEVEL_RESTART = 4,
};

enum LightType {
    LIGHT_DIRECTIONAL = 0,
    LIGHT_AMBIENT_4 = 4,
    LIGHT_AMBIENT_5 = 5,
};

// Light_t::flags
enum : uint32_t {
    LIGHT_AFFECTS_OBJECTS = 1,
    LIGHT_AFFECTS_ALL = 3,  // objects and map
};

enum EntityClass {
    CLASS_HUNTER = 0x1F,
    CLASS_SHADOW_PLANE = 0x81,
    CLASS_PLAYER = 0x20F,
    CLASS_COLLECTABLE = 0x1001,
    CLASS_WEAPON = 0x3001,
    CLASS_THROWABLE = 0x7001,
};

// CEntity::classFlags
enum : uint32_t {
    CLASSFLAGS_PED = 7,
    CLASSFLAGS_COLLECTABLE = 0x1001,
};

// CEntity::flags
enum : uint32_t {
    ENTITY_FLAG_1 = 1,  // drawn without a view test
    ENTITY_FLAG_FORCED_RENDER = 0x10,
};

// CTypeData::flags
enum : uint32_t {
    TYPE_FLAG_20 = 0x20,
    TYPE_FLAG_400000 = 0x400000,  // always drawn in the see-through pass
    TYPE_FLAG_MIRROR = 0x1000000,
};

// DirectInput scan codes
enum {
    kKeyW = 0x11,
    kKeyA = 0x1E,
    kKeyS = 0x1F,
    kKeyD = 0x20,
    kKeyUp = 0xC8,
    kKeyLeft = 0xCB,
    kKeyRight = 0xCD,
    kKeyDown = 0xD0,
    kNoKey = 0xFF,
};

// Buttons that speed the debug camera up.
static const uint32_t kButtonFast1 = 0x800;
static const uint32_t kButtonFast2 = 0x400;

static const int32_t kNumLevelNames = 128;
static const int32_t kNumKeyEvents = 10;
static const int32_t kHitEntity = 8;  // ColResult_t::hitKind
static const int32_t kGameStatePlaying = 1;
static const int32_t kBoneRoot = 1000;
static const uint32_t kPlayerFlag100 = 0x100;
static const float kFloatMax = 3.4028234663852886e+38f;

extern "C" {
// Level list
extern const char* g_ScriptCursor_0075B0E0;
extern char g_ScriptToken_0075A448[];
extern LevelName g_LevelNames_006EBF90[kNumLevelNames];
extern LevelName g_LevelFolders_006EB580[kNumLevelNames];
extern int32_t g_NumLevels_006EC99C;
extern LevelMap g_LevelMaps_0075D290[];
extern StdVector<StdString> g_LevelNames_0075C29C;  // here: the DIRECTORY_TO_SKIP entries

// Scene
extern Light_t* g_WorldLight_00788BE8;
extern Light_t* g_WorldLight_00788BF4;
extern Light_t* g_EntityLight_00788BEC;
extern Light_t* g_ExtraWorldLight_00788BF0;
extern int32_t g_LightsChanged_00788BE0;
extern World_t* g_World_0078947C;
extern Camera_t* g_Camera_00789488;
extern Camera_t* g_FrontendCamera_0075B6F0;
extern CPlayer* g_Player_00789490;
extern CEntity* g_Mirror_00789494;  // the mirror whose reflection is drawn
extern LinkedListNode_t* g_WorldEntityList_007575F0;
extern EntityList_t g_RenderQueueA_007894C8;  // everything in the view sphere
extern EntityList_t g_RenderQueueB_007895BC;  // hunters
extern EntityList_t g_RenderQueueC_007894E4;  // other solid entities
extern CSphere_t g_ViewSphere_0077D748;       // around the view frustum
extern ViewFrustum_t g_ViewFrustum_0077D6B0;
extern uint8_t g_0076F67C;  // draws every entity of the queue without a view test
extern LevelSettings_t g_LevelSettings_00789510;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern DataStreamManager* g_DataStreamManager_0078946C;

// Game state
extern float g_FrameTime_006ECE68;  // seconds
extern uint32_t g_FrameDeltaMs_006ECE5C;
extern int32_t g_FrameCounter_00697ED4;
extern int32_t g_FreeHeapBytes_007894BC;
extern int32_t g_Paused_0078949C;
extern bool g_Unknown_0076E5B3;  // like g_Paused, stops the game clock; the inventory selector is open
extern int32_t g_Unknown_0078FB4C;
extern int32_t g_LeaveLevel_007894A0;
extern int32_t g_LevelOutcome_006D3830;  // LevelOutcome
extern int32_t g_GameState_006D3834;     // 1 while playing
extern bool g_Unknown_00789463;          // ends the level and goes straight to the level progression
extern int32_t g_Unknown_007894A4;       // set while there is no player (?)
extern int32_t g_Unknown_007894A8;
extern int32_t g_Unknown_0075B0F0;
extern int32_t g_Unknown_0075B0F4;  // blocks menu input while set
extern int32_t g_Unknown_0075B130;
extern int32_t g_Unknown_0075B6FC;  // leaves the level when set (?)
extern uint8_t g_0076F860;          // the colour ramp is on
extern AISystem_t g_AISystem_0075F720;
extern cDMAudio g_DMAudio_00696ED8;
extern GameApp* g_GameApp_0079E700;

// Input
extern InputState_t g_InputState_0076BE7C;
extern KeyEvent_t g_KeyEvents_0076BEA0[kNumKeyEvents];
extern int32_t g_InputEnabled_006B17C4;

// Level list
// @abi 0x0053F310 void()
void TextScript_SkipToken_0053F310();
// @abi 0x007AA460 eax(ecx,s0,s1)
StdString* string_assign_007AA460(StdString* self, const char* text, uint32_t length);
// @abi 0x00546CE0 void(ecx,s0)
void string_push_back_00546CE0(StdVector<StdString>* self, const StdString* value);
// @abi 0x005463C0 void(s0)
void BuildLevelTable_005463C0(int32_t numLevels);

// Memory
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005248B0 eax(s0)
int32_t FreeThunk_005248B0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580750 void(ecx,s0,s1,s2)
void Heap_t_GetFreeListStats_00580750(Heap_t* self, int32_t* numBlocks, int32_t* totalBytes, int32_t* largest);
// @abi 0x005807A0 void(ecx,s0,s1)
void Heap_t_GetBinStats_005807A0(Heap_t* self, int32_t* numBlocks, int32_t* totalBytes);

// Maths
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* a, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0057EF20 void(ecx,s0)
void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057F6A0 void(ecx,s0,s1)
void Matrix_Rotate_0057F6A0(Matrix* self, const Vec4* axis, float angle);

// Collision
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x0042DFF0 void(ecx,s0)
void ColLine_t_SetStart_0042DFF0(ColLine_t* self, const Vec4* start);
// @abi 0x0042E020 void(ecx,s0)
void ColLine_t_SetEnd_0042E020(ColLine_t* self, const Vec4* end);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004D65C0 eax(ecx,s0,s1,s2,s3,s4,s5)
int32_t ColLine_t_FindEntityHitExClear_004D65C0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                                ColResult_t* result, float* distance, int32_t boundsOnly);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D56C0 eax(ecx,s0,s1)
int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance);

// Lights and frames
// @abi 0x005C1120 st0(s0,s1)
float GetLightLevelAt_005C1120(const Vec4* point, float a2);
// Returns colour.
// @abi 0x005CFE00 eax(ecx,s0,s1,s2)
Vec4* WorldSector_t_GetColourAtPoint_005CFE00(WorldSector_t* self, Vec4* colour, int32_t triangle, const Vec3* point);
// @abi 0x005C0C60 eax(ecx,s0)
Light_t* Light_t_Construct_005C0C60(Light_t* self, word_t type);
// @abi 0x0052D040 eax()
Light_t* Light_Create_0052D040();
// Stores the colour of a light.
// @abi 0x004E19E0 void(ecx,s0)
void SetPositionOverride_004E19E0(Light_t* self, const Vec4* colour);
// @abi 0x005C1510 void(s0)
void AddWorldLights_005C1510(World_t* world);
// @abi 0x005CD070 eax()
StdVector<Light_t*>* World_t_GetStaticLightList_005CD070();
// @abi 0x005CD060 eax()
StdVector<Light_t*>* World_t_GetDynamicLightList_005CD060();
// @abi 0x005C24D0 void(s0,s1)
void Light_t_CollectVisibleLights_005C24D0(StdVector<Light_t*>* lights, StdVector<Light_t*>* visible);
// @abi 0x004F73E0 eax()
Frame_t* AllocBoneNode_004F73E0();
// @abi 0x005C0A30 void(ecx,s0,s1)
void Frame_t_Rotate_005C0A30(Frame_t* self, const Vec4* axis, float angle);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// Entities
// @abi 0x004E1DB0 eax(ecx)
int32_t CEntity_GetClassId_004E1DB0(CEntity* self);
// @abi 0x004E2730 al(ecx)
bool CEntity_IsInVisibleSector_004E2730(CEntity* self);
// @abi 0x004E7110 void(ecx,s0:b)
void CEntity_UpdateLod_004E7110(CEntity* self, bool quiet);
// @abi 0x004033CC void(ecx,s0)
void CEntityAnim_Update_004033CC(void* self, CEntity* entity);
// @abi 0x004F7E00 eax(ecx,s0)
Frame_t* CPed_GetBoneNode_004F7E00(CPed* self, int32_t boneId);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004E7E50 void(ecx,s0,s1)
void EntityList_t_CollectInSphereFiltered_004E7E50(EntityList_t* self, const void* sphere, void* filter);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
EntityIterator* VectorEraseRange_005C2470(EntityList_t* self, EntityIterator* result, void* firstContainer, CEntity** first,
                                          void* lastContainer, CEntity** last);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(EntityList_t* self, CEntity* const* value);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// Tests a box against the view; not 0 when it can be seen.
// @abi 0x0041CAB1 eax(ecx,s0,s1,s2,s3)
int32_t ViewFrustum_t_DrawPlaneQuad_0041CAB1(ViewFrustum_t* self, const void* halfExtents, const void* centre,
                                             const Matrix* matrix, int32_t* firstPlane);
// @abi 0x00402FB6 void(s0)
void AddTransparentEntity_00402FB6(CEntity* entity);
// @abi 0x005C5420 void(s0,s1:b)
void RenderEntityList_005C5420(EntityList_t* list, bool preRender);

// Frame update
// @abi 0x004E1150 void()
void NullStub_004E1150();
// @abi 0x004A8940 void()
void UpdateVisionTargets_004A8940();
// @abi 0x005895F0 void(s0)
void UpdateTextOverlays_005895F0(int32_t timeStepMs);
// @abi 0x005227A0 void()
void UpdateCombatTurns_005227A0();
// @abi 0x005C4620 void()
void UpdatePause_005C4620();
// @abi 0x004B1870 void()
void Clock_t_Tick_004B1870();
// @abi 0x004040A2 eax(s0,s1)
int32_t IsActionActive_004040A2(int32_t action, int32_t held);
// @abi 0x00569CF0 void(ecx)
void AISystem_t_Update_00569CF0(AISystem_t* self);
// @abi 0x004EBEE0 void()
void UpdateAll_004EBEE0();
// @abi 0x00604FD0 void()
void CWeaponManager_t_Update_00604FD0();
// @abi 0x005F4210 void(s0)
void CEffectManager_t_Update_005F4210(float seconds);
// @abi 0x005F2D00 void()
void CRubbish_t_Update_005F2D00();
// @abi 0x005F0EE0 void()
void CVermin_t_Update_005F0EE0();
// @abi 0x005F7840 void()
void CWeather_t_Update_005F7840();
// @abi 0x005E3A80 void()
void CClouds_t_Update_005E3A80();
// @abi 0x005F9530 void()
void UpdateSearchLights_005F9530();
// @abi 0x00585E20 void(ecx)
void StreamedLevelSectorManager_Update_00585E20(StreamedLevelSectorManager* self);
// @abi 0x00584A10 void(ecx)
void DataStreamManager_Update_00584A10(DataStreamManager* self);
// @abi 0x005E0080 void(s0)
void ProcessAll_005E0080(int32_t runEntityScripts);
// @abi 0x005AF720 void(s0)
void Sub_005AF720(int32_t time);
// @abi 0x005AF790 al()
bool Sub_005AF790();
// @abi 0x004C5960 void(ecx)
void cDMAudio_Service_004C5960(cDMAudio* self);
// @abi 0x005C34B0 void(s0)
void EndScene_005C34B0(Camera_t* camera);
// @abi 0x005B80D0 eax(ecx,s0)
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t clear);
// @abi 0x0060B610 void(s0)
void Begin2D_0060B610(int32_t action);
// @abi 0x0042041B void(s0,s1,s2,s3,s4,s5,s6,s7,s8,s9:b,s10,s11)
void CIm_t_DrawSprite_0042041B(float x, float y, float width, float height, int32_t red, int32_t green, int32_t blue, int32_t alpha,
                               void* texture, bool adjustForAspect, word_t flushArg1, word_t flushArg2);
// @abi 0x005B7720 void()
void ClearCurrentCamera_005B7720();
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
// @abi 0x00426B91 eax(ecx)
String_t* Page_GetName_00426B91(void* self);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x00598F80 void(ecx)
void CPlayer_UpdateInventorySelection_00598F80(CPlayer* self);
// @abi 0x0054F600 void(s0)
void RadarIcon_UpdateAll_0054F600(float seconds);
// @abi 0x005C3060 void()
void UpdateQuitPrompt_005C3060();
// @abi 0x00549490 eax(s0)
word_t SetMessageScreen_00549490(int32_t screen);
// @abi 0x005D0A00 void()
void UpdateCutscene_005D0A00();
// @abi 0x005C4710 void()
void UpdateMirrorVisibility_005C4710();
// @abi 0x00547070 eax(s0)
Vec2* Mouse_GetDelta_00547070(Vec2* result);
}

// Seconds since the last frame, never 0.
static inline float NonZeroFrameTime()
{
    return g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 9.999999747378752e-05f;
}

// ---- Level list -------------------------------------------------------------------------------

static void ReadToken()
{
    sscanf(g_ScriptCursor_0075B0E0, "%s", g_ScriptToken_0075A448);
    TextScript_SkipToken_0053F310();
}

static bool TokenIs(const char* word)
{
    return strcmp(g_ScriptToken_0075A448, word) == 0;
}

static void CopyName(char* to, const char* from)
{
    do {
        *to++ = *from;
    } while (*from++ != '\0');
}

// Reads LEVELS.txt: the names of the levels in order and the directories to skip. Then copies the
// names to the folder table and gives every level the same map rectangle.
// @fn 0x00546D90 void()
extern "C" void LevelList_OnToken_00546D90()
{
    for (int32_t i = 0; i < kNumLevelNames; i++) {
        g_LevelNames_006EBF90[i].text[0] = '-';
        g_LevelNames_006EBF90[i].text[1] = '\0';
        g_LevelFolders_006EB580[i].text[0] = '-';
        g_LevelFolders_006EB580[i].text[1] = '\0';
    }

    int32_t numLevels = 0;
    ReadToken();
    while (!TokenIs("<END>")) {
        if (TokenIs("ENABLE_LEVEL_ORDER")) {
            int32_t ignored = 0;
            sscanf(g_ScriptCursor_0075B0E0, "%d", &ignored);
            TextScript_SkipToken_0053F310();
        } else if (TokenIs("DIRECTORY_TO_SKIP")) {
            char directory[256];
            sscanf(g_ScriptCursor_0075B0E0, "%s", directory);
            TextScript_SkipToken_0053F310();

            StdString text;
            text.capacity = 15;
            text.length = 0;
            text.text.inPlace[0] = '\0';
            string_assign_007AA460(&text, directory, (uint32_t)strlen(directory));
            string_push_back_00546CE0(&g_LevelNames_0075C29C, &text);
            if (text.capacity >= 16) {
                Mem_Free_00580EF0(text.text.heap);
            }
        } else if (TokenIs("LEVEL")) {
            sscanf(g_ScriptCursor_0075B0E0, "%s", g_LevelNames_006EBF90[numLevels].text);
            TextScript_SkipToken_0053F310();
            numLevels++;
        }
        ReadToken();
    }

    g_NumLevels_006EC99C = numLevels;
    BuildLevelTable_005463C0(numLevels);

    int32_t count = g_NumLevels_006EC99C;
    for (int32_t i = 0; i < count; i++) {
        CopyName(g_LevelFolders_006EB580[i].text, g_LevelNames_006EBF90[i].text);
        LevelMap* map = &g_LevelMaps_0075D290[i];
        map->unk_0 = 0;
        map->worldX1 = 270.0f;
        map->worldZ1 = 143.0f;
        map->worldX2 = 458.0f;
        map->worldZ2 = 1.0f;
        map->mapX1 = 55.0f;
        map->mapY1 = 104.0f;
        map->mapX2 = 457.0f;
        map->mapY2 = 408.0f;
    }
}

// ---- Lights -----------------------------------------------------------------------------------

static inline CEntity* HitEntity(const ColResult_t* result)
{
    return result->hitKind == kHitEntity ? result->entity : nullptr;
}

static inline float AtMostOne(float value)
{
    return value > 1.0f ? 1.0f : value;
}

// The colour of the light at a point, taken from what lies up to 10 units below it. A shadow
// plane gives its own ambient colour, dimmed by its fade, and is returned in *shadowPlane;
// otherwise the light level is added to the colour of the world triangle, or to grey if there is none.
// @fn 0x005C1160 eax(s0,s1,s2,s3,s4)
extern "C" Vec4* GetLightColourAt_005C1160(Vec4* out, const Vec4* point, CEntity** shadowPlane, int32_t testEntities, float a5)
{
    float level = GetLightLevelAt_005C1120(point, a5);
    if (!(level < 1.0f)) {
        level = 1.0f;
    } else if (!(level > 0.0f)) {
        level = 0.0f;
    }

    Vec4 start = {0.0f, 0.2f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, &start, point);
    Vec4 end = {0.0f, -10.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&end, &end, point);

    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, &start, &end);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = kFloatMax;
    *shadowPlane = nullptr;

    if (testEntities != 0 && ColLine_t_FindEntityHitExClear_004D65C0(&line, 0xFFFFFF7F, 1, 0, &hit, &distance, 0) != 0
        && CEntity_GetClassId_004E1DB0(HitEntity(&hit)) == CLASS_SHADOW_PLANE && HitEntity(&hit)->fadeAlpha != 0) {
        CEntity* entity = HitEntity(&hit);
        float fade = (float)((uint8_t)entity->fadeAlpha / 255.0);
        Vec4 ambient = AT(Vec4, &entity->ambientColour, 0);
        *shadowPlane = entity;

        double strength = 1.0 - fade;
        out->x = (float)(ambient.x * strength);
        out->y = (float)(ambient.y * strength);
        out->z = (float)(ambient.z * strength);
        out->w = ambient.w;
        return out;
    }

    distance = kFloatMax;
    if (ColLine_t_FindWorldHit_004D5BC0(&line, &hit, &distance) != 0) {
        const WorldTriangleHit* triangle = (const WorldTriangleHit*)hit.entity;
        Vec4 colour;
        const Vec4* found =
            WorldSector_t_GetColourAtPoint_005CFE00((WorldSector_t*)hit.worldSector, &colour, triangle->index, &hit.point);
        float red = AtMostOne((float)((double)found->x + level));
        float green = AtMostOne((float)((double)found->y + level));
        float blue = AtMostOne((float)((double)found->z + level));
        float alpha = found->w;
        out->x = red;
        out->y = green;
        out->z = blue;
        out->w = alpha;
        return out;
    }

    float grey = AtMostOne((float)(level + 0.5));
    out->x = grey;
    out->y = grey;
    out->z = grey;
    out->w = 0.0f;  // left uninitialised in the original
    return out;
}

static void SetLightColour(Light_t* light, float red, float green, float blue)
{
    g_LightsChanged_00788BE0 = 1;
    light->colour[0] = red;
    light->colour[1] = green;
    light->colour[2] = blue;
    light->colour[3] = 0.0f;  // left uninitialised in the original
}

static Light_t* NewLight(LightType type)
{
    Light_t* memory = (Light_t*)Mem_Alloc_00580ED0(sizeof(Light_t));
    return memory != nullptr ? Light_t_Construct_005C0C60(memory, type) : nullptr;
}

// Turns a light's new frame by 90 degrees around x, so that the light points down.
static void SetLightFrame(Light_t* light, Frame_t* frame)
{
    g_LightsChanged_00788BE0 = 1;
    light->frame = frame;
    Vec4 axis = {1.0f, 0.0f, 0.0f, 0.0f};
    Frame_t_Rotate_005C0A30(frame, &axis, 90.0f);
}

// Creates the lights of a level: two black ambient ones and two dim directional ones, and adds
// them to the world. Returns 0 without a world or when memory runs out.
// @fn 0x005C1620 eax(s0)
extern "C" int32_t InitWorldLights_005C1620(World_t* world)
{
    if (world == nullptr) {
        return 0;
    }

    g_WorldLight_00788BE8 = NewLight(LIGHT_AMBIENT_5);
    if (g_WorldLight_00788BE8 == nullptr) {
        return 0;
    }
    g_WorldLight_00788BE8->flags = LIGHT_AFFECTS_ALL;
    SetLightColour(g_WorldLight_00788BE8, 0.0f, 0.0f, 0.0f);
    g_WorldLight_00788BE8->flags &= ~LIGHT_AFFECTS_ALL;

    g_WorldLight_00788BF4 = NewLight(LIGHT_AMBIENT_4);
    // The original tests the first light again here, not the one just made.
    if (g_WorldLight_00788BE8 == nullptr) {
        Mem_Free_00580EF0(nullptr);
        g_WorldLight_00788BE8 = nullptr;
        return 0;
    }
    g_WorldLight_00788BF4->flags = LIGHT_AFFECTS_OBJECTS;
    SetLightColour(g_WorldLight_00788BF4, 0.0f, 0.0f, 0.0f);

    g_EntityLight_00788BEC = NewLight(LIGHT_DIRECTIONAL);
    if (g_EntityLight_00788BEC == nullptr) {
        Mem_Free_00580EF0(g_WorldLight_00788BE8);
        Mem_Free_00580EF0(g_WorldLight_00788BF4);
        g_WorldLight_00788BE8 = nullptr;
        g_WorldLight_00788BF4 = nullptr;
        return 0;
    }
    g_EntityLight_00788BEC->flags = LIGHT_AFFECTS_OBJECTS;
    SetLightColour(g_EntityLight_00788BEC, 0.05f, 0.1f, 0.25f);
    g_EntityLight_00788BEC->radius = 20.0f;

    Frame_t* frame = AllocBoneNode_004F73E0();
    if (frame == nullptr) {
        FreeThunk_005248B0(g_WorldLight_00788BE8);
        FreeThunk_005248B0(g_WorldLight_00788BF4);
        FreeThunk_005248B0(g_EntityLight_00788BEC);
        g_EntityLight_00788BEC = nullptr;
        g_WorldLight_00788BF4 = nullptr;
        g_WorldLight_00788BE8 = nullptr;
        return 0;
    }
    SetLightFrame(g_EntityLight_00788BEC, frame);

    g_ExtraWorldLight_00788BF0 = Light_Create_0052D040();
    if (g_ExtraWorldLight_00788BF0 == nullptr) {
        FreeThunk_005248B0(g_EntityLight_00788BEC);
        FreeThunk_005248B0(g_WorldLight_00788BE8);
        FreeThunk_005248B0(g_WorldLight_00788BF4);
        g_EntityLight_00788BEC = nullptr;
        g_WorldLight_00788BE8 = nullptr;
        g_WorldLight_00788BF4 = nullptr;
        return 0;
    }
    g_ExtraWorldLight_00788BF0->flags = LIGHT_AFFECTS_OBJECTS;
    Vec4 colour = {0.05f, 0.1f, 0.25f, 0.0f};  // w is left uninitialised in the original
    SetPositionOverride_004E19E0(g_ExtraWorldLight_00788BF0, &colour);
    g_LightsChanged_00788BE0 = 1;
    g_ExtraWorldLight_00788BF0->radius = 5.0f;

    frame = AllocBoneNode_004F73E0();
    if (frame == nullptr) {
        FreeThunk_005248B0(g_WorldLight_00788BE8);
        FreeThunk_005248B0(g_WorldLight_00788BF4);
        FreeThunk_005248B0(g_EntityLight_00788BEC);
        FreeThunk_005248B0(g_ExtraWorldLight_00788BF0);
        g_EntityLight_00788BEC = nullptr;
        g_WorldLight_00788BF4 = nullptr;
        g_WorldLight_00788BE8 = nullptr;
        g_ExtraWorldLight_00788BF0 = nullptr;
        return 0;
    }
    SetLightFrame(g_ExtraWorldLight_00788BF0, frame);

    AddWorldLights_005C1510(world);
    return 1;
}

// ---- Debug camera -----------------------------------------------------------------------------

static bool IsKeyInEvents(int32_t scanCode)
{
    for (const KeyEvent_t& event : g_KeyEvents_0076BEA0) {
        if (event.scanCode == scanCode) {
            return true;
        }
        if (event.scanCode == kNoKey) {
            break;
        }
    }
    return false;
}

// Flies the camera freely: move with the left stick, WASD or the arrow keys, look with the right
// stick or the mouse; two buttons make it faster.
// @fn 0x005C4050 void()
extern "C" void UpdateDebugCamera_005C4050()
{
    float moveX = g_InputState_0076BE7C.moveX;
    Matrix* matrix = &((Frame_t*)g_Camera_00789488->frame)->local;
    float moveY = g_InputState_0076BE7C.moveY;
    float lookX = g_InputState_0076BE7C.lookX;
    float lookY = g_InputState_0076BE7C.lookY;
    Matrix_Orthonormalise_0057EF20(matrix, matrix);

    if (lookX == 0.0f && lookY == 0.0f) {
        Vec2 buffer;
        const Vec2* mouse = Mouse_GetDelta_00547070(&buffer);
        lookX = (float)(mouse->x * 0.25);
        lookY = (float)(mouse->y * 0.25);
    }

    bool inputEnabled = g_InputEnabled_006B17C4 != 0;
    if (moveX == 0.0f && moveY == 0.0f && inputEnabled) {
        if (IsKeyInEvents(kKeyUp) || IsKeyInEvents(kKeyW)) {
            moveY = 1.0f;
        }
        if (IsKeyInEvents(kKeyDown) || IsKeyInEvents(kKeyS)) {
            moveY = -1.0f;
        }
        if (IsKeyInEvents(kKeyLeft) || IsKeyInEvents(kKeyA)) {
            moveX = -1.0f;
        }
        if (IsKeyInEvents(kKeyRight) || IsKeyInEvents(kKeyD)) {
            moveX = 1.0f;
        }
    }

    float speed = 9.0f;
    if (inputEnabled) {
        uint32_t active = g_InputState_0076BE7C.buttons & ~g_InputState_0076BE7C.heldButtons;
        bool fast1 = (active & kButtonFast1) != 0;
        bool fast2 = (active & kButtonFast2) != 0;
        if (fast1 || fast2) {
            speed = 45.0f;
        }
        if (fast1 && fast2) {
            speed = (float)(speed * 4.0);
        }
    }

    double step = (double)NonZeroFrameTime() * speed;
    moveX = (float)(step * moveX);
    moveY = (float)((step + step) * moveY);
    float turn = (float)(NonZeroFrameTime() * 90.0);
    lookX = (float)((double)turn * lookX);
    lookY = (float)((double)turn * lookY);

    // Turn around the world's up axis, as seen from the camera, then around the camera's own x axis.
    Vec4 localUp = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix inverse = {};
    inverse.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&inverse, matrix, false);
    Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&localUp, &up, &inverse);
    Matrix_Rotate_0057F6A0(matrix, &localUp, -lookX);
    Vec4 right = {1.0f, 0.0f, 0.0f, 0.0f};
    Matrix_Rotate_0057F6A0(matrix, &right, lookY);

    float* position = matrix->m[3];
    Vec4 side = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&side, matrix->m[0], moveX);
    Vec4 forward = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&forward, matrix->m[2], moveY);
    Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&move, &forward, &side);
    Vec3_Add_0060D800(position, position, &move);

    // A vertical movement whose input is always 0 in this version.
    position[1] = (float)((double)NonZeroFrameTime() * speed * 0.0 + position[1]);
    Frame_t_MarkDirty_005C0820((Frame_t*)g_Camera_00789488->frame);
}

// ---- Frame update -----------------------------------------------------------------------------

// Shows the fade of the colour ramp to its end, then a black screen, once the level is completed.
static void FinishCompletedLevel()
{
    Sub_005AF720(30);
    Camera_t* camera = g_FrontendCamera_0075B6F0;
    while (g_0076F860 != 0) {
        cDMAudio_Service_004C5960(&g_DMAudio_00696ED8);
        Sub_005AF790();
        EndScene_005C34B0(camera);
        void* platform = g_GameApp_0079E700->platform;
        CallThis<void>(VFUNC(platform, 0xC), platform);
    }
    Camera_t_BeginScene_005B80D0(g_Camera_00789488, 1);
    Begin2D_0060B610(0);
    CIm_t_DrawSprite_0042041B(0.0f, 0.0f, 1.0f, 1.0f, 0, 0, 0, 255, nullptr, false, 0, 0);
    Begin2D_0060B610(1);
    ClearCurrentCamera_005B7720();
}

// One frame of a level: AI, entities, effects and scripts, or only the menus while it is paused.
// Returns 0 when the level is to be left.
// @fn 0x005C4D90 eax()
extern "C" int32_t Update_005C4D90()
{
    int32_t numBlocks;
    int32_t listBytes;
    int32_t largest;
    Heap_t_GetFreeListStats_00580750(GetHeap_00580E30(), &numBlocks, &listBytes, &largest);
    int32_t numBinBlocks;
    int32_t binBytes;
    Heap_t_GetBinStats_005807A0(GetHeap_00580E30(), &numBinBlocks, &binBytes);
    g_FreeHeapBytes_007894BC = binBytes + listBytes;

    NullStub_004E1150();  // is given the frame time
    UpdateVisionTargets_004A8940();
    uint32_t elapsedMs = g_FrameDeltaMs_006ECE5C;
    UpdateTextOverlays_005895F0(elapsedMs > 0 ? (int32_t)elapsedMs : 1);
    UpdateCombatTurns_005227A0();
    UpdatePause_005C4620();
    Clock_t_Tick_004B1870();

    bool selectingInventory = g_Unknown_0076E5B3 && IsActionActive_004040A2(15, 0) == 0;
    if (g_Paused_0078949C == 0 && !selectingInventory) {
        AISystem_t_Update_00569CF0(&g_AISystem_0075F720);
        NullStub_004E1150();
        UpdateAll_004EBEE0();
        CWeaponManager_t_Update_00604FD0();
        if (g_LevelSettings_00789510.enableSfx != 0) {
            CEffectManager_t_Update_005F4210(NonZeroFrameTime());
        }
        if (g_LevelSettings_00789510.enableRubbish != 0) {
            CRubbish_t_Update_005F2D00();
        }
        if (g_LevelSettings_00789510.enableRats != 0) {
            CVermin_t_Update_005F0EE0();
        }
        if (g_LevelSettings_00789510.enableWeather != 0) {
            CWeather_t_Update_005F7840();
        }
        if (g_LevelSettings_00789510.enableClouds != 0) {
            CClouds_t_Update_005E3A80();
        }
        UpdateSearchLights_005F9530();
        if (g_LevelSettings_00789510.enableFogPatches != 0) {
            NullStub_004E1150();
        }
        if (g_IsLevelStreamed_00789461) {
            StreamedLevelSectorManager_Update_00585E20(g_SectorManager_00789464);
        }
        DataStreamManager_Update_00584A10(g_DataStreamManager_0078946C);
        ProcessAll_005E0080(1);
        if (g_LevelOutcome_006D3830 == LEVEL_COMPLETED) {
            FinishCompletedLevel();
        }
    } else {
        void* page = MenuManager_t_GetInstance_00562DF0()->currentPage;
        if (page != nullptr && !String_t_Equals_005FDA80(Page_GetName_00426B91(page), "ingame controls")) {
            NullStub_004E1150();
        }
        if (g_Unknown_0078FB4C != 0) {
            ProcessAll_005E0080(0);
        }
        if (selectingInventory) {
            CPlayer_UpdateInventorySelection_00598F80(g_Player_00789490);
        }
    }

    StdVector<Light_t*>* staticLights = World_t_GetStaticLightList_005CD070();
    StdVector<Light_t*>* dynamicLights = World_t_GetDynamicLightList_005CD060();
    Light_t_CollectVisibleLights_005C24D0(dynamicLights, staticLights);
    RadarIcon_UpdateAll_0054F600(NonZeroFrameTime());
    UpdateQuitPrompt_005C3060();

    int32_t outcome = g_LevelOutcome_006D3830;
    if (g_LeaveLevel_007894A0 != 0) {
        if (outcome == LEVEL_RESTART) {
            g_LeaveLevel_007894A0 = 0;
            return 0;
        }
        if (outcome == LEVEL_QUIT) {
            g_LeaveLevel_007894A0 = 0;
            SetMessageScreen_00549490(0);
            return 0;
        }
    }
    if (g_Unknown_00789463 || outcome == LEVEL_COMPLETED) {
        return 0;
    }

    if ((g_Player_00789490->playerFlags & kPlayerFlag100) != 0 || g_GameState_006D3834 != kGameStatePlaying) {
        UpdateCutscene_005D0A00();
    }
    if (g_Unknown_0075B6FC != 0) {
        g_LeaveLevel_007894A0 = 0;
        return 0;
    }
    if (g_Unknown_0075B130 != 0) {
        g_Unknown_0075B0F0 = 1;
        g_Unknown_0075B130 = 1;
        g_Unknown_0075B0F4 = 0;
    }
    if (g_Unknown_007894A4 != 0 && g_Unknown_007894A8 == 0 && g_Unknown_0075B0F4 == 0) {
        UpdateDebugCamera_005C4050();
    }
    return 1;
}

// ---- Drawing ----------------------------------------------------------------------------------

static inline Frame_t* EntityFrame(const CEntity* entity)
{
    return ((const Clump_t*)entity->clump)->rootFrame;
}

// Finds the mirror to draw a reflection in: the nearest one less than 10 units away that the camera
// is in front of, at the same height, looking at it, with no wall in between.
// @fn 0x005C5130 void()
extern "C" void FindNearestFlaggedEntity_005C5130()
{
    g_Mirror_00789494 = nullptr;
    Vec4 cameraPosition = AT(Vec4, ((Frame_t*)g_Camera_00789488->frame)->local.m[3], 0);
    float nearest = kFloatMax;

    for (LinkedListNode_t* node = g_WorldEntityList_007575F0; node != nullptr; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if (entity == nullptr || (((const CTypeData*)entity->typeData)->flags & TYPE_FLAG_MIRROR) == 0) {
            continue;
        }

        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, &cameraPosition, EntityFrame(entity)->local.m[3]);
        float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);
        if (!(nearest > distanceSquared) || !(distanceSquared < 100.0f)) {
            continue;
        }

        float reach = (float)(entity->boundRadius + 2.0);
        Vec4 centre = AT(Vec4, &entity->boundCentre, 0);
        Vec4 mirrorNormal = AT(Vec4, EntityFrame(entity)->local.m[2], 0);
        Vec4 cameraForward = AT(Vec4, ((Frame_t*)g_Camera_00789488->frame)->local.m[2], 0);
        Vec4 toCamera = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toCamera, &cameraPosition, &centre);
        float inFront = Vec3_Dot_0060D8E0(&mirrorNormal, &toCamera);

        // Further away the camera has to look at the mirror more directly.
        float maxFacing = 0.25f;
        if (inFront > 2.0f) {
            maxFacing = -0.15f;
        }
        if (!((double)centre.y + reach > cameraPosition.y) || !((double)centre.y - reach < cameraPosition.y)) {
            continue;
        }
        if (!(maxFacing > Vec3_Dot_0060D8E0(&mirrorNormal, &cameraForward)) || !(inFront > 0.0f)) {
            continue;
        }

        Vec4 scaled;
        Vec4 target;
        VectorAdd_004308D0(&target, &centre, VectorScale_00430900(&scaled, &mirrorNormal, 0.2f));
        ColLine_t line;
        ColLine_t_ColLine_t_00414A60(&line);
        ColLine_t_SetStart_0042DFF0(&line, &cameraPosition);
        ColLine_t_SetEnd_0042E020(&line, &target);
        ColResult_t hit;
        ColResult_t_Constructor_004DEB10(&hit);
        float distance = 200.0f;
        if (ColLine_t_HitWorldClosest_004D56C0(&line, &hit, &distance) == 0) {
            g_Mirror_00789494 = entity;
            nearest = distanceSquared;
        }
    }

    UpdateMirrorVisibility_005C4710();
}

// The vector's checked clear().
static void ClearQueue(EntityList_t* queue)
{
    CEntity** last = queue->end;
    if (queue->begin > last) {
        _invalid_parameter_noinfo_00618954();
    }
    CEntity** first = queue->begin;
    if (first > queue->end) {
        _invalid_parameter_noinfo_00618954();
    }
    EntityIterator result;
    VectorEraseRange_005C2470(queue, &result, queue, first, queue, last);
}

static inline bool IsPed(const CEntity* entity)
{
    return (entity->classFlags & CLASSFLAGS_PED) == CLASSFLAGS_PED;
}

// Whether the entity's box is in view; for a ped also with the box around its root bone.
static bool IsInView(CEntity* entity)
{
    const CTypeData* type = (const CTypeData*)entity->typeData;
    int32_t* firstPlane = &AT(int32_t, entity, 0x68);  // where the next test starts
    if (ViewFrustum_t_DrawPlaneQuad_0041CAB1(&g_ViewFrustum_0077D6B0, &type->boundHalfExtents, &entity->boundCentre,
                                             &EntityFrame(entity)->local, firstPlane)
        != 0) {
        return true;
    }
    if (!IsPed(entity)) {
        return false;
    }
    Frame_t* bone = CPed_GetBoneNode_004F7E00((CPed*)entity, kBoneRoot);
    if (bone == nullptr) {
        return false;
    }
    Frame_t* frame = EntityFrame(entity);
    if (bone->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(bone);
    }
    type = (const CTypeData*)entity->typeData;
    return ViewFrustum_t_DrawPlaneQuad_0041CAB1(&g_ViewFrustum_0077D6B0, &type->boundHalfExtents, bone->world.m[3], &frame->local,
                                                firstPlane)
        != 0;
}

// Marks an entity as drawn in this frame and lets it catch up when it was not drawn in the last one.
static void MarkDrawn(CEntity* entity)
{
    bool wasDrawn = entity->forcedRenderFrame >= g_FrameCounter_00697ED4 - 1;
    entity->flags |= ENTITY_FLAG_FORCED_RENDER;
    entity->forcedRenderFrame = g_FrameCounter_00697ED4;
    if (!wasDrawn) {
        if (IsPed(entity)) {
            CEntityAnim_Update_004033CC(entity->entityAnim, entity);
        }
        CallThis<void>(VFUNC(entity, 0x50), entity, 0);
    }

    CEntity* head = IsPed(entity) ? (CEntity*)((CPed*)entity)->head : nullptr;
    if (head != nullptr) {
        head->flags |= ENTITY_FLAG_FORCED_RENDER;
        wasDrawn = head->forcedRenderFrame >= g_FrameCounter_00697ED4 - 1;
        head->forcedRenderFrame = g_FrameCounter_00697ED4;
        if (!wasDrawn) {
            CallThis<void>(VFUNC(head, 0x50), head, 0);
        }
    }
}

// Puts an entity in the list it is drawn from. The player is in none, it is drawn separately.
static void QueueEntity(CEntity* entity)
{
    const CTypeData* type = (const CTypeData*)entity->typeData;
    bool isSolid = (entity->classFlags & CLASSFLAGS_COLLECTABLE) == CLASSFLAGS_COLLECTABLE
        || ((uint8_t)entity->fadeAlpha == 0xFF && (type->flags & TYPE_FLAG_20) == 0);
    if (!isSolid || (type->flags & TYPE_FLAG_400000) != 0) {
        AddTransparentEntity_00402FB6(entity);
        return;
    }

    switch ((int32_t)type->classId) {
    case CLASS_COLLECTABLE:
    case CLASS_WEAPON:
    case CLASS_THROWABLE:
        AddTransparentEntity_00402FB6(entity);
        break;
    case CLASS_PLAYER:
        break;
    case CLASS_HUNTER:
        VectorPushBack4_004ACA20(&g_RenderQueueB_007895BC, &entity);
        break;
    default:
        VectorPushBack4_004ACA20(&g_RenderQueueC_007894E4, &entity);
        break;
    }
}

// Collects the entities in view, updates their level of detail, and draws the solid ones: first the
// hunters, then the rest. See-through ones go to their own list for later.
// @fn 0x005C55B0 void()
extern "C" void RenderEntities_005C55B0()
{
    bool drawAll = g_0076F67C != 0;
    ClearQueue(&g_RenderQueueA_007894C8);
    ClearQueue(&g_RenderQueueB_007895BC);
    ClearQueue(&g_RenderQueueC_007894E4);

    if (g_GameState_006D3834 == kGameStatePlaying) {
        EntityList_t_CollectInSphereFiltered_004E7E50(&g_RenderQueueA_007894C8, &g_ViewSphere_0077D748, nullptr);
    } else {
        // Everything in the world: a sphere around its box.
        Vec4 boxMax = AT(Vec4, g_World_0078947C->boxMax, 0);
        Vec4 boxMin = AT(Vec4, g_World_0078947C->boxMin, 0);
        Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&sum, &boxMin, &boxMax);
        Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&centre, &sum, 0.5f);

        boxMin = AT(Vec4, g_World_0078947C->boxMin, 0);
        boxMax = AT(Vec4, g_World_0078947C->boxMax, 0);
        Vec4 diagonal = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&diagonal, &boxMax, &boxMin);
        float radius = (float)(Vec3_Length_0060DA40(&diagonal) * 0.5);
        SearchSphere_t sphere;
        SearchSphere_t_Constructor_0043EA00(&sphere, &centre, radius);
        EntityList_t_CollectInSphereFiltered_004E7E50(&g_RenderQueueA_007894C8, &sphere, nullptr);
    }

    for (CEntity* entity = EntityList_t_First_007D8970(&g_RenderQueueA_007894C8); entity != nullptr;
         entity = EntityList_t_Next_007D8A30(&g_RenderQueueA_007894C8)) {
        if (!((const CTypeData*)entity->typeData)->hasModel) {
            continue;
        }
        if (!drawAll && (entity->flags & ENTITY_FLAG_1) == 0 && !IsInView(entity)) {
            continue;
        }
        if (!CEntity_IsInVisibleSector_004E2730(entity)) {
            continue;
        }

        CallThis<void>(VFUNC(entity, 0x10), entity);
        CEntity_UpdateLod_004E7110(entity, false);
        if (entity->fadeAlpha == 0) {
            continue;
        }
        MarkDrawn(entity);
        if ((entity->flags & (ENTITY_FLAG_1 | ENTITY_FLAG_FORCED_RENDER)) != 0
            || (IsPed(entity) && ((CPed*)entity)->carryPartner != nullptr)) {
            QueueEntity(entity);
        }
    }

    g_EntityLight_00788BEC->flags |= LIGHT_AFFECTS_ALL;
    RenderEntityList_005C5420(&g_RenderQueueB_007895BC, false);
    RenderEntityList_005C5420(&g_RenderQueueC_007894E4, true);
    g_EntityLight_00788BEC->flags &= ~LIGHT_AFFECTS_ALL;
}
