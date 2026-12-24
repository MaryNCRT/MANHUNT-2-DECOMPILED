// Scene lists, pausing and level settings: the sorted list of see-through entities, opening the
// pause menu, parts of LevelSettings_t, and start-up/exit code of a few level globals.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntityInstanceStore_t.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/CollectableEffect_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/LevelSettings_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MenuManager_t.h"
#include "mh2/classes/String_t.h"

// MSVC std::vector<CEntity*>.
struct EntityVector {
    void* unk_0;
    CEntity** begin;
    CEntity** end;
    CEntity** capacityEnd;
};
MH2_SIZE(EntityVector, 0x10);

// The iterator VectorInsert4 hands back.
struct EntityVectorIterator {
    EntityVector* owner;
    CEntity** position;
};

struct SortedEntity {
    CEntity* entity;
    float distanceSquared;  // to the camera
};
MH2_SIZE(SortedEntity, 8);

// MSVC std::vector<CollectableEffect_t>; LevelSettings_t::fxLists points to three.
struct EffectVector {
    void* unk_0;
    CollectableEffect_t* begin;
    CollectableEffect_t* end;
    CollectableEffect_t* capacityEnd;
};
MH2_SIZE(EffectVector, 0x10);
MH2_SIZE(CollectableEffect_t, 0x54);

// MSVC std::vector<std::string>.
struct LevelNameVector {
    void* unk_0;
    void* begin;
    void* end;
    void* capacityEnd;
};
MH2_SIZE(LevelNameVector, 0x10);

struct InstanceStoreEntry {
    void* memory;
    uint8_t unk_4[0xC];
};

static const int32_t kMaxSortedEntities = 256;
static const int32_t kInstanceStoreEntries = 128;
static const int32_t kFxListCount = 3;
static const uint32_t kPedFlag200 = 0x200;
static const uint32_t kLight_AffectsAll = 3;  // Light_t::flags: 1 objects, 2 map

extern "C" {
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;
extern EntityVector g_TransparentEntities_007895D4;
extern bool g_TransparentEntitiesChanged_006D3838;           // the sorted list is out of date
extern SortedEntity g_SortedTransparentEntities_00788C50[256];  // farthest first, ends at a null entity
extern Light_t* g_EntityLight_00788BEC;
extern float g_WeatherFarClip_006D8D38;
extern bool g_Unknown_0076E5B3;                              // like g_Paused, stops the game clock
extern LevelSettings_t g_LevelSettings_00789510;
extern LevelNameVector g_LevelNames_0075C29C;
extern CEntityInstanceStore_t g_EntityInstanceStore_00758870;
extern String_t g_BookendExecutionNamesA_007976D8[2];
extern String_t g_BookendExecutionNamesB_007976E8[2];

void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
float Vec3_LengthSquared_0060DA30(const Vec3* v);
int CompareDistance_005C3280(const void* a, const void* b);
void ResetMousePosition_0056F560();
// @abi 0x00562DF0 eax()
MenuManager_t* MenuManager_t_GetInstance_00562DF0();
String_t* MenuManager_t_GetSavePageName_00561BD0();
// @abi 0x00562B00 void(ecx,s0,s1)
void MenuManager_t_OpenPageByName_00562B00(MenuManager_t* self, String_t* name, int32_t openMode);
// @abi 0x00562A80 void(ecx,s0:b)
void MenuManager_t_SetNoiseLayersEnabled_00562A80(MenuManager_t* self, bool enabled);
// @abi 0x00562680 void(ecx,s0:b)
void MenuManager_t_SetActive_00562680(MenuManager_t* self, bool active);
word_t CColourRamp_t_Restore_00606B60(word_t a1);
// @abi 0x00606B80 eax(s0,s1,s2,s3)
word_t CColourRamp_t_PushRamp_00606B80(word_t a1, const char* texture, int32_t row, float time);
word_t SetPaused_005C3BD0(word_t paused);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t flag, int32_t on);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x007D0540 void(ecx,s0,s1,s2,s3)
void VectorInsert4_007D0540(EntityVector* self, EntityVectorIterator* result, EntityVector* owner, CEntity** position,
                            CEntity* const* value);
void Mem_Free_00580EF0(void* memory);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
String_t* String_t_String_t_005FDE50(String_t* self, const char* text);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// Destroys its argument itself.
// @abi 0x0053CFF0 void(s0:2)
void Paths_BuildCashNames_0053CFF0(String_t name);
// @abi 0x005FDA30 eax()
void* GetBookendModels_005FDA30();
// @abi 0x005FD7C0 void(ecx)
void BookendModels_Unload_005FD7C0(void* self);
void* CollectableEffect_t_Constructor_004DF870(CollectableEffect_t* self);
// @abi 0x004DF9B0 al(ecx,s0)
bool CollectableEffect_t_LoadRecord_004DF9B0(CollectableEffect_t* self, CIniFileHandler* ini);
// @abi 0x005C98D0 void(ecx,s0)
void VectorPushBack_005C98D0(EffectVector* self, const CollectableEffect_t* value);
// @abi 0x00523C00 void(ecx)
void CEntityInstanceStore_t_Clear_00523C00(CEntityInstanceStore_t* self);
// @abi 0x00545AC0 void(s0,s1,s2,s3:b)
void string_destroyRange_00545AC0(void* begin, void* end, void* allocator, uint8_t tag);

void StaticDtorBookendExecutionNamesB_006372D0();
void StaticDtorBookendExecutionNamesA_00637300();
}

// Rebuilds the list of see-through entities, farthest from the camera first, if it has changed.
// @fn 0x005C3DB0 void()
extern "C" void SortTransparentEntities_005C3DB0()
{
    if (!g_TransparentEntitiesChanged_006D3838) {
        return;
    }

    int32_t count = 0;
    for (uint32_t i = 0;; i++) {
        CEntity** entities = g_TransparentEntities_007895D4.begin;
        if (entities == nullptr || i >= (uint32_t)(g_TransparentEntities_007895D4.end - entities)) {
            break;
        }
        CEntity* entity = entities[i];
        g_SortedTransparentEntities_00788C50[count].entity = entity;

        Frame_t* cameraFrame = (Frame_t*)g_Camera_00789488->frame;
        Frame_t* entityFrame = ((Clump_t*)entity->clump)->rootFrame;
        Vec4 toEntity = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830((Vec3*)&toEntity, (Vec3*)entityFrame->local.m[3], (Vec3*)cameraFrame->local.m[3]);
        g_SortedTransparentEntities_00788C50[count].distanceSquared = Vec3_LengthSquared_0060DA30((Vec3*)&toEntity);

        count++;
        if (count == kMaxSortedEntities) {
            break;
        }
    }

    qsort(g_SortedTransparentEntities_00788C50, count, sizeof(SortedEntity), CompareDistance_005C3280);
    if (count < kMaxSortedEntities) {
        g_SortedTransparentEntities_00788C50[count].entity = nullptr;
    }
    g_TransparentEntitiesChanged_006D3838 = false;
}

// Draws the see-through entities from far to near, with the entity light affecting objects and map meanwhile.
// @fn 0x005C3E80 void()
extern "C" void RenderTransparentEntities_005C3E80()
{
    SortTransparentEntities_005C3DB0();

    Light_t* light = g_EntityLight_00788BEC;
    bool wasSet = (light->flags & kLight_AffectsAll) != 0;
    light->flags |= kLight_AffectsAll;

    for (int32_t i = 0; i < kMaxSortedEntities; i++) {
        SortedEntity* sorted = &g_SortedTransparentEntities_00788C50[i];
        if (sorted->entity == nullptr) {
            break;
        }
        CallThis<void>(VFUNC(sorted->entity, 0x34), sorted->entity);
        CallThis<void>(VFUNC(sorted->entity, 0x30), sorted->entity);  // the entity is read again here
    }

    if (!wasSet) {
        g_EntityLight_00788BEC->flags &= ~kLight_AffectsAll;
    }
}

// Shows the menu over the game and pauses it; openPage also goes to the menu's save page.
// @fn 0x005C4520 void(s0:b)
extern "C" void OpenPauseMenu_005C4520(bool openPage)
{
    ResetMousePosition_0056F560();
    g_Unknown_0076E5B3 = false;
    if (openPage) {
        MenuManager_t* menu = MenuManager_t_GetInstance_00562DF0();
        MenuManager_t_OpenPageByName_00562B00(menu, MenuManager_t_GetSavePageName_00561BD0(), 1);
        MenuManager_t_SetNoiseLayersEnabled_00562A80(menu, true);
    }
    MenuManager_t_SetActive_00562680(MenuManager_t_GetInstance_00562DF0(), true);
    CColourRamp_t_Restore_00606B60(0);
    CColourRamp_t_PushRamp_00606B80(0, "FE_colramps", 1, 0.0f);
    SetPaused_005C3BD0(1);
}

// Opens the pause menu, unless a menu is already active.
// @fn 0x005C45E0 void()
extern "C" void PauseGame_005C45E0()
{
    if (MenuManager_t_GetInstance_00562DF0()->active) {
        return;
    }
    CPed* player = (CPed*)g_Player_00789490;
    if ((player->pedFlags & kPedFlag200) == 0) {
        CPed_SetPedFlag_004F95C0(player, kPedFlag200, 1);
    }
    OpenPauseMenu_005C4520(true);
}

// Draws every entity of a list; preRender also makes the virtual call at 34 before each one.
// @fn 0x005C5420 void(s0,s1:b)
extern "C" void RenderEntityList_005C5420(EntityList_t* list, bool preRender)
{
    CEntity* entity = EntityList_t_First_007D8970(list);
    while (entity != nullptr) {
        if (preRender) {
            CallThis<void>(VFUNC(entity, 0x34), entity);
        }
        CallThis<void>(VFUNC(entity, 0x30), entity);
        entity = EntityList_t_Next_007D8A30(list);
    }
}

// Adds an entity to the see-through list, unless it is there already.
// @fn 0x00402FB6 void(s0)
extern "C" void AddTransparentEntity_00402FB6(CEntity* entity)
{
    EntityVector* list = &g_TransparentEntities_007895D4;
    CEntity** begin = list->begin;
    CEntity** end = list->end;

    if (begin != nullptr) {
        uint32_t count = (uint32_t)(end - begin);
        for (uint32_t i = 0; i < count; i++) {
            if (begin[i] == entity) {
                return;
            }
        }
        if (count < (uint32_t)(list->capacityEnd - begin)) {
            *end = entity;
            list->end = end + 1;
            g_TransparentEntitiesChanged_006D3838 = true;
            return;
        }
    }

    // No room left: the vector's own insert grows it.
    if (begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    EntityVectorIterator inserted;
    VectorInsert4_007D0540(list, &inserted, list, end, &entity);
    g_TransparentEntitiesChanged_006D3838 = true;
}

// Empties the see-through list and gives its memory back.
// @fn 0x005C5BD0 void()
extern "C" void ClearTransparentList_005C5BD0()
{
    CEntity** memory = g_TransparentEntities_007895D4.begin;
    g_TransparentEntities_007895D4.begin = nullptr;
    g_TransparentEntities_007895D4.end = nullptr;
    g_TransparentEntities_007895D4.capacityEnd = nullptr;
    g_SortedTransparentEntities_00788C50[0].entity = nullptr;
    if (memory != nullptr) {
        Mem_Free_00580EF0(memory);
    }
}

// Gives the camera the level's clip distances; with weather on, the far one is a global instead.
// @fn 0x005C71D0 void(ecx)
extern "C" void LevelSettings_t_ApplyClipPlanes_005C71D0(LevelSettings_t* self)
{
    AT(float, g_Camera_00789488, 0xF0) = self->nearClip;
    AT(float, g_Camera_00789488, 0xF4) = self->enableWeather != 0 ? g_WeatherFarClip_006D8D38 : self->farClip;
}

// Reads the player section of the level settings: MODEL names the player's model and textures.
// @fn 0x005C8650 void(ecx,s0)
extern "C" void LevelSettings_t_ParsePlayer_005C8650(LevelSettings_t* self, CIniFileHandler* ini)
{
    String_t key;
    String_t_String_t_005FDDF0(&key, 0x100);
    while (CIniFileHandler_ReadKey_0053B190(ini, &key)) {
        if (String_t_Equals_005FDA80(&key, "MODEL")) {
            String_t model;
            String_t_String_t_005FDA60(&model);
            CIniFileHandler_ReadString_0053B8F0(ini, &model);
            String_t copy;
            String_t_String_t_005FDE20(&copy, &model);
            Paths_BuildCashNames_0053CFF0(copy);
            String_t_Dtor_005FDB40(&model);
        }
    }
    String_t_Dtor_005FDB40(&key);
}

// Values used for whatever the level's settings file leaves out.
// @fn 0x005C86F0 void(ecx)
extern "C" void LevelSettings_t_SetDefaults_005C86F0(LevelSettings_t* self)
{
    self->hasLightDirection = false;
    self->enableSafezoneCheck = 1;
    self->audioBoostLevel = 0;
    self->headSwap = 0;
    self->scares = 3;

    String_t model;
    String_t_String_t_005FDE50(&model, "Player_Bod-BROKEN");
    Paths_BuildCashNames_0053CFF0(model);

    self->heliAlertDistance = 25.0f;
    self->gunReactionDelay = 800;
    self->hideRampInTime = 2.0f;
    self->hideRampOutTime = 0.5f;
}

// Empties the effect lists, the bookend executions and the ramp names when a level is unloaded.
// @fn 0x005C9A70 void(ecx)
extern "C" void LevelSettings_t_Destruct_005C9A70(LevelSettings_t* self)
{
    for (int32_t i = 0; i < kFxListCount; i++) {
        EffectVector* list = (EffectVector*)self->fxLists + i;
        CollectableEffect_t* memory = list->begin;
        list->begin = nullptr;
        list->end = nullptr;
        list->capacityEnd = nullptr;
        if (memory != nullptr) {
            Mem_Free_00580EF0(memory);
        }
    }
    BookendModels_Unload_005FD7C0(GetBookendModels_005FDA30());
    String_t_Dtor_005FDB40(&self->baseRampTexture);
    String_t_Dtor_005FDB40(&self->bookendRampTexture);
    String_t_Dtor_005FDB40(&self->hideRampTexture);
}

// Reads one effect record and adds it to one of the three effect lists.
// @fn 0x005C9B10 void(ecx,s0,s1)
extern "C" void LevelSettings_t_ParseFx_005C9B10(LevelSettings_t* self, int32_t listIndex, CIniFileHandler* ini)
{
    CollectableEffect_t effect;
    CollectableEffect_t_Constructor_004DF870(&effect);
    if (CollectableEffect_t_LoadRecord_004DF9B0(&effect, ini)) {
        VectorPushBack_005C98D0((EffectVector*)self->fxLists + listIndex, &effect);
    }
}

// @fn 0x006354B0 void()
extern "C" void StaticInitBookendExecutionNamesB_006354B0()
{
    for (int32_t i = 0; i < 2; i++) {
        String_t_String_t_005FDA60(&g_BookendExecutionNamesB_007976E8[i]);
    }
    atexit(StaticDtorBookendExecutionNamesB_006372D0);
}

// @fn 0x006354E0 void()
extern "C" void StaticInitBookendExecutionNamesA_006354E0()
{
    for (int32_t i = 0; i < 2; i++) {
        String_t_String_t_005FDA60(&g_BookendExecutionNamesA_007976D8[i]);
    }
    atexit(StaticDtorBookendExecutionNamesA_00637300);
}

// Clears the store, then frees the memory of each entry, last one first.
// @fn 0x00635F00 void()
extern "C" void StaticDtorEntityInstanceStore_00635F00()
{
    CEntityInstanceStore_t_Clear_00523C00(&g_EntityInstanceStore_00758870);
    InstanceStoreEntry* entries = &AT(InstanceStoreEntry, &g_EntityInstanceStore_00758870, 4);
    for (int32_t i = kInstanceStoreEntries - 1; i >= 0; i--) {
        Mem_Free_00580EF0(entries[i].memory);
    }
}

// @fn 0x006365F0 void()
extern "C" void StaticDtorLevelNames_006365F0()
{
    LevelNameVector* names = &g_LevelNames_0075C29C;
    if (names->begin != nullptr) {
        // The last two are never read; the original leaves the tag uninitialised.
        string_destroyRange_00545AC0(names->begin, names->end, names, 0);
        Mem_Free_00580EF0(names->begin);
    }
    names->begin = nullptr;
    names->end = nullptr;
    names->capacityEnd = nullptr;
}

// Destroys the global level settings at exit. The original uses delete where delete[] was needed:
// only the first effect list is destroyed, and the pointer freed is 4 bytes into its allocation.
// @fn 0x00636E40 void()
extern "C" void StaticDtorLevelSettings_00636E40()
{
    LevelSettings_t* settings = &g_LevelSettings_00789510;
    EffectVector* fxLists = (EffectVector*)settings->fxLists;
    if (fxLists != nullptr) {
        if (fxLists->begin != nullptr) {
            Mem_Free_00580EF0(fxLists->begin);
        }
        fxLists->begin = nullptr;
        fxLists->end = nullptr;
        fxLists->capacityEnd = nullptr;
        Mem_Free_00580EF0(fxLists);
    }
    String_t_Dtor_005FDB40(&settings->hideRampTexture);
    String_t_Dtor_005FDB40(&settings->bookendRampTexture);
    String_t_Dtor_005FDB40(&settings->baseRampTexture);
}

// @fn 0x006372D0 void()
extern "C" void StaticDtorBookendExecutionNamesB_006372D0()
{
    for (int32_t i = 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&g_BookendExecutionNamesB_007976E8[i]);
    }
}

// @fn 0x00637300 void()
extern "C" void StaticDtorBookendExecutionNamesA_00637300()
{
    for (int32_t i = 1; i >= 0; i--) {
        String_t_Dtor_005FDB40(&g_BookendExecutionNamesA_007976D8[i]);
    }
}
