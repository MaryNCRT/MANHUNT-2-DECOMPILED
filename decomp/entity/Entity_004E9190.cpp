// Loading and looking up entity type data, collision archetypes, texture animations and entity
// names, plus per-level entity set-up and the small functions of the type data classes.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/AttackAnimMap_t.h"
#include "mh2/classes/CCharacter.h"
#include "mh2/classes/CCharacterTypeData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntitySoundData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/COddEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPedTypeData.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/CUseableTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/EntityNameHash_t.h"
#include "mh2/classes/EntityShadowManager.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/JitterEffect_t.h"
#include "mh2/classes/ModelEntry_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnimLink_t.h"
#include "mh2/classes/TextureAnim_t.h"

// Box and line as the level files store them: two points, w unused.
struct Vec4Pair {
    Vec4 a;
    Vec4 b;
};
MH2_SIZE(Vec4Pair, 0x20);

struct StreamSphere {
    Vec4 centre;
    float radius;
};
MH2_SIZE(StreamSphere, 0x14);

// Frames gathered by a frame callback.
struct FrameCollector {
    Frame_t** frames;
    int32_t count;
    Frame_t* storage[64];
};

struct EntityNameEntry {
    const char* name;
    CEntity* entity;
};

// One bucket of the entity name hash: a std::vector as MSVC 2005 lays it out.
struct EntityNameBucket {
    uint32_t unused;
    EntityNameEntry* begin;
    EntityNameEntry* end;
    EntityNameEntry* capacityEnd;
};
MH2_SIZE(EntityNameBucket, 0x10);

// A checked vector iterator: the vector it belongs to and a position.
struct EntityNameIterator {
    EntityNameBucket* owner;
    EntityNameEntry* position;
};

enum { kNumEntityNameBuckets = 256 };
enum { kEntityStateDataSize = 0x4B000 };
enum {
    kEntityRemoved = 2,
    kEntityVisibleMask = 0x11,
    kEntityRemovalQueued = 0x20,  // deletion waits for one more update
    kEntityGridExcluded = 0x800,
};
enum { kClassLightBits = 0x401 };

extern "C" {
extern PtrList_t g_CollisionArchetypes_00758650;
extern PtrList_t g_TextureAnims_0075758C;
extern PtrList_t g_EntitySoundData_007575C4;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_DynamicEntities_00757624;
extern EntityNameHash_t g_EntityNameHash_00757638;
extern int32_t g_NumEntityNames_00757554;
extern AttackAnimMap_t* g_AttackAnimMap_00757550;
extern uint8_t g_RestoreEntityStates_0075754A;
extern int32_t g_InstFileLoaded_00757584;
extern CPed* g_PlayerEntity_0075752C;
extern CPed* g_Player_00789490;
extern uint8_t* g_SaveProfile_007604B0;
extern uint8_t g_EntityInstBuffer_0070C520[];
extern uint8_t g_InstFileName_0075964C[];
extern uint8_t g_GlobalDataFolder_0075961C[];
extern uint8_t g_TextureAnimFileName_00759784[];
extern String_t g_PathBuffer_00758638;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern FixedPool_t g_FramePool_00788BC4;
extern ModelList_t g_ModelList_006ECE38;
extern ModelList_t g_LevelModels_007575B4;
extern uint8_t g_MemPhaseFlag_006B324C;
extern uint8_t g_SavedMemPhaseFlag_0076CEFC;
extern uint8_t g_LightningActive_00796136;
extern uint32_t g_FullLightLevelGuard_00758680;
extern float g_FullLightLevel_0075867C;
extern uint8_t vt_CEntitySoundData_0065C400[];
extern uint8_t vt_CTypeData_0065C40C[];
extern uint8_t vt_CUseableTypeData_0065E6D8[];

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);
void _invalid_parameter_noinfo_00618954();
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x00539E60 eax(ecx,s0,s1:2,s3:2)
EntityNameIterator* vector_t_Erase8_00539E60(EntityNameBucket* self, EntityNameIterator* result, EntityNameIterator first,
                                             EntityNameIterator last);

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void* String_t_AssignString_005FDD40(String_t* self, uint8_t* other);
void* String_t_AppendString_005FE050(String_t* self, uint8_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
word_t ReturnArgument_005B6F40(word_t value);

void* Frame_t_GetName_005C07A0(Frame_t* self);
bool Frame_t_ForAllChildren_005C07F0(Frame_t* self, void* callback, void* data);
// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);
// @abi 0x004E8B80 eax(s0,s1)
void* AtomicCb_DetachFrame_004E8B80(void* atomic, Frame_t* frame);
// @abi 0x005BC2B0 eax(ecx,s0)
ModelEntry_t* ModelList_t_FindByName_005BC2B0(ModelList_t* self, const char* name);

float Stream_ReadFloat_004E90A0(void* stream);

bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self);
void CIniFileHandler_ReadCString_0053B6F0(CIniFileHandler* self, char* text);
// The manager object the original passes in ecx is never used.
// @abi 0x005BC760 ax(s0)
int16_t MaterialManager_t_FromName_005BC760(const char* name);

// @abi 0x004DFEA0 eax()
TextureAnim_t* TextureAnim_t_Create_004DFEA0();
// @abi 0x004EB760 void(s0:b)
void LoadTextureAnimFields_004EB760(bool alreadyOpen);
// @abi 0x004EB610 void()
void LoadPhysicsTypeData_004EB610();
// @abi 0x004EBD00 void()
void LoadEntitySoundData_004EBD00();
// @abi 0x004EB350 eax()
int32_t LoadEntityTypeData_004EB350();
// @abi 0x004EBAD0 eax()
int32_t LoadCollisionFile_004EBAD0();
// @abi 0x004E93B0 void()
void ResolveTypeData_004E93B0();

// @abi 0x004E8D10 eax(s0)
int32_t ClumpHasLods_004E8D10(Clump_t* clump);
// @abi 0x004E8CA0 eax(s0,s1)
int32_t CollectLodAtomics_004E8CA0(CEntity* entity, Frame_t* frame);
void CEntity_SetNumLods_004E22C0(CEntity* self, word_t numLods);
// @abi 0x0041CDE6 void(ecx)
void CEntity_UpdateAmbientLight_0041CDE6(CEntity* self);
// @abi 0x004E8280 void(ecx)
void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self);
// @abi 0x004E5D90 void(ecx)
void CEntity_Render_004E5D90(CEntity* self);
void CPed_SetUseable_004F8B20(CPed* self, void* useable);

void DestroyEntityManager_005E0150(CEntity* entity);
// @abi 0x004EB9A0 void(s0)
void RemoveEntityFromTriggers_004EB9A0(CEntity* entity);
// @abi 0x00403076 eax()
EntityShadowManager* EntityShadowManager_GetInstance_00403076();
void EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager* self);
// @abi 0x005E9820 void()
void CCoronas_t_RegisterLevelLights_005E9820();

bool RegisterAttackAnims_00512330(AttackAnimMap_t* map);
// @abi 0x004E9000 eax(s0)
int32_t ReadEntityInstFile_004E9000(uint8_t* fileName);
// @abi 0x004E9D70 void()
void LoadEntityInstances_004E9D70();
void EnvironmentalExecution_LinkAll_00536F00();
// @abi 0x004EC550 void()
void LinkDoubleDoors_004EC550();
// @abi 0x004E90D0 void()
void InitHunters_004E90D0();
void NullStub_004E1150();
// Writes the state of every entity into the buffer.
// @abi 0x004EC6A0 void(s0)
void SaveEntityStates_004EC6A0(uint8_t* data);
// @abi 0x004EC480 eax(ecx,s0)
CEntity** EntityNameHash_t_Find_004EC480(EntityNameHash_t* self, const char** name);
// @abi 0x004EC920 void(ecx,s0)
void EntityNameHash_t_Erase_004EC920(EntityNameHash_t* self, const char** name);

void* JitterEffect_t_JitterEffect_t_005F7E70(JitterEffect_t* self, word_t entity, word_t kind);
// @abi 0x005F7F20 void(ecx)
void JitterEffect_t_Render_005F7F20(JitterEffect_t* self);
void COddEntity_Destructor_004ED210(COddEntity* self);

// @abi 0x004ED3A0 eax(ecx,s0)
CTypeData* CTypeData_Constructor_004ED3A0(CTypeData* self, word_t classId);
// @abi 0x004DFCF0 eax(ecx)
void* CUseableTypeData_Destructor_004DFCF0(CUseableTypeData* self);
void Sub_005B6CE0(CTypeData* self);
word_t Sub_004E9070();
}

// Steps a list's built-in cursor: returns the current item, or null at the end.
template <class T> static T* NextItem(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    T* item = (T*)node->data;
    list->cursor = node->next;
    return item;
}

template <class T> static T* FirstItem(PtrList_t* list)
{
    list->cursor = list->head;
    return NextItem<T>(list);
}

static void DeleteFrame(Frame_t* frame)
{
    if (frame) {
        Frame_t_Destruct_005C0750(frame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
    }
}

// Finds a loaded collision archetype by name, or null.
// @fn 0x004E9190 eax(s0)
extern "C" ColArchetype_t* FindCollisionArchetype_004E9190(const char* name)
{
    PtrList_t* list = &g_CollisionArchetypes_00758650;
    for (ColArchetype_t* item = FirstItem<ColArchetype_t>(list); item; item = NextItem<ColArchetype_t>(list)) {
        if (String_t_Equals_005FDA80((String_t*)&item->name, name)) {
            return item;
        }
    }
    return nullptr;
}

// Frame callback that only walks the whole tree below the frame; what it once did with the
// frames is gone.
// @fn 0x004E91F0 al(s0,s1)
extern "C" bool FrameCb_Recurse_004E91F0(Frame_t* frame, void* data)
{
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&FrameCb_Recurse_004E91F0, data);
    return true;
}

// Looks through a frame, its later siblings and their children for a collision helper ("Col" or
// "col" in the name). The first one on each level is detached from its atomics and destroyed.
// @fn 0x004E9210 void(s0,s1)
extern "C" void DestroyHelperFrames_004E9210(Clump_t* clump, Frame_t* frame)
{
    do {
        const char* name = (const char*)Frame_t_GetName_005C07A0(frame);
        if (strstr(name, "Col") || strstr(name, "col")) {
            Clump_t_ForAllAtomics_005BBC40(clump, (void*)&AtomicCb_DetachFrame_004E8B80, frame);
            DeleteFrame(frame);
            return;
        }
        if (frame->child) {
            DestroyHelperFrames_004E9210(clump, frame->child);
        }
        frame = frame->next;
    } while (frame);
}

// Removes the helper frames from a clump. The callback never collects anything, so in practice
// the search by name always runs.
// @fn 0x004E92B0 void(s0)
extern "C" void StripClumpHelpers_004E92B0(Clump_t* clump)
{
    Frame_t* root = clump->rootFrame;
    if (!root->child) {
        return;
    }
    FrameCollector collector;
    collector.frames = collector.storage;
    collector.count = 0;
    Frame_t_ForAllChildren_005C07F0(root, (void*)&FrameCb_Recurse_004E91F0, &collector);

    int32_t count = collector.count;
    for (int32_t i = 0; i < count; i++) {
        DeleteFrame(collector.storage[i]);
    }
    if (count <= 0) {
        DestroyHelperFrames_004E9210(clump, root->child);
    }
}

// Prepares a freshly set clump: strips helper frames and collects its detail levels.
// @fn 0x004E9340 void(s0)
extern "C" void SetupEntityLods_004E9340(CEntity* entity)
{
    Clump_t* clump = (Clump_t*)entity->clump;
    StripClumpHelpers_004E92B0(clump);
    for (int32_t i = 0; i < 5; i++) {
        entity->lodAtomics[i] = nullptr;
    }
    if (ClumpHasLods_004E8D10(clump)) {
        CEntity_SetNumLods_004E22C0(entity, CollectLodAtomics_004E8CA0(entity, clump->rootFrame));
    } else {
        CEntity_SetNumLods_004E22C0(entity, 1);
    }
}

// Reads three floats; w becomes 0.
// @fn 0x004E9520 eax(esi,edi)
extern "C" Vec4* Stream_ReadVec3_004E9520(Vec4* out, void* stream)
{
    out->x = Stream_ReadFloat_004E90A0(stream);
    out->y = Stream_ReadFloat_004E90A0(stream);
    out->z = Stream_ReadFloat_004E90A0(stream);
    out->w = 0.0f;
    return out;
}

// @fn 0x004E9550 eax(ebx,edi)
extern "C" Vec4* Stream_ReadVec3To_004E9550(Vec4* out, void* stream)
{
    Vec4 value;
    *out = *Stream_ReadVec3_004E9520(&value, stream);
    return out;
}

// Reads a centre and a radius.
// @fn 0x004E95A0 eax(s0,s1)
extern "C" StreamSphere* Stream_ReadSphere_004E95A0(StreamSphere* out, void* stream)
{
    Vec4 centre;
    out->centre = *Stream_ReadVec3_004E9520(&centre, stream);
    out->radius = Stream_ReadFloat_004E90A0(stream);
    return out;
}

// Reads the two corners of a box. The box is first set to an empty one (1 to -1).
// @fn 0x004E95E0 eax(esi,eax)
extern "C" Vec4Pair* Stream_ReadBox_004E95E0(Vec4Pair* out, void* stream)
{
    out->a = {1.0f, 1.0f, 1.0f, 0.0f};
    out->b = {-1.0f, -1.0f, -1.0f, 0.0f};
    Vec4Pair box;
    Stream_ReadVec3To_004E9550(&box.a, stream);
    Stream_ReadVec3To_004E9550(&box.b, stream);
    *out = box;
    return out;
}

// Reads the start and the end of a line.
// @fn 0x004E9660 eax(ebx,eax)
extern "C" Vec4Pair* Stream_ReadLine_004E9660(Vec4Pair* out, void* stream)
{
    Vec4 point;
    out->a = *Stream_ReadVec3_004E9520(&point, stream);
    out->b = *Stream_ReadVec3_004E9520(&point, stream);
    return out;
}

// Finds a texture animation by name, or null.
// @fn 0x004E9860 eax(s0)
extern "C" TextureAnim_t* FindTextureAnim_004E9860(const char* name)
{
    PtrList_t* list = &g_TextureAnims_0075758C;
    for (TextureAnim_t* item = FirstItem<TextureAnim_t>(list); item; item = NextItem<TextureAnim_t>(list)) {
        if (String_t_Equals_005FDA80((String_t*)&item->name, name)) {
            return item;
        }
    }
    return nullptr;
}

// Finds an entity sound record by name, or null.
// @fn 0x004E98A0 eax(s0)
extern "C" CEntitySoundData* FindEntitySoundData_004E98A0(const char* name)
{
    PtrList_t* list = &g_EntitySoundData_007575C4;
    for (CEntitySoundData* item = FirstItem<CEntitySoundData>(list); item; item = NextItem<CEntitySoundData>(list)) {
        if (String_t_Equals_005FDA80((String_t*)&item->name, name)) {
            return item;
        }
    }
    return nullptr;
}

// Recomputes the ambient light of every entity, dynamic ones first. Also lets the player into the
// collision grid again.
// @fn 0x004EA420 void()
extern "C" void UpdateAllAmbientLight_004EA420()
{
    PtrList_t* list = &g_DynamicEntities_00757624;
    for (CEntity* entity = FirstItem<CEntity>(list); entity; entity = NextItem<CEntity>(list)) {
        CEntity_UpdateAmbientLight_0041CDE6(entity);
    }
    list = &g_StaticEntities_007575EC;
    for (CEntity* entity = FirstItem<CEntity>(list); entity; entity = NextItem<CEntity>(list)) {
        CEntity_UpdateAmbientLight_0041CDE6(entity);
    }
    if (g_Player_00789490) {
        g_Player_00789490->flags &= ~(uint32_t)kEntityGridExcluded;
    }
}

// Puts every static entity into its level sector and grid cells.
// @fn 0x004EA4C0 void()
extern "C" void UpdateStaticSectors_004EA4C0()
{
    PtrList_t* list = &g_StaticEntities_007575EC;
    for (CEntity* entity = FirstItem<CEntity>(list); entity; entity = NextItem<CEntity>(list)) {
        CEntity_UpdateSectorAndGrid_004E8280(entity);
    }
}

// Calls virtual function 0x50 (matrix update) on the dynamic entities that are drawn.
// @fn 0x004EA600 void()
extern "C" void UpdateRenderedMatrices_004EA600()
{
    PtrList_t* list = &g_DynamicEntities_00757624;
    for (CEntity* entity = FirstItem<CEntity>(list); entity; entity = NextItem<CEntity>(list)) {
        if (entity->flags & kEntityVisibleMask) {
            CallThis<void>(VFUNC(entity, 0x50), entity, (int32_t)0);
        }
    }
}

// Loads the texture animation file: one pass makes a record per section, a second reads the fields.
// @fn 0x004EBC30 void()
extern "C" void LoadTextureAnims_004EBC30()
{
    String_t section;
    String_t unused;
    String_t_String_t_005FDDF0(&section, 0x100);
    String_t_String_t_005FDDF0(&unused, 0x100);

    uint8_t* folder = (uint8_t*)ReturnArgument_005B6F40((word_t)g_GlobalDataFolder_0075961C);
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, folder);
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, g_TextureAnimFileName_00759784);
    CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &g_PathBuffer_00758638, 0);

    while (CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, &section)) {
        TextureAnim_t* anim = TextureAnim_t_Create_004DFEA0();
        CStrId_t_SetString_005FDD60((String_t*)&anim->name, section.text);
        PtrList_t_PushFront_00556F10(&g_TextureAnims_0075758C, anim);
    }
    CIniFileHandler_Rewind_0053AF20(&g_IniFileHandler_006ECD10);
    LoadTextureAnimFields_004EB760(true);

    String_t_Dtor_005FDB40(&unused);
    String_t_Dtor_005FDB40(&section);
}

// Deletes an entity that is marked as removed, else calls its virtual function 0x48 (update).
// Returns 1 when the entity was deleted.
// @fn 0x00415AC5 eax(s0)
extern "C" int32_t UpdateOrDeleteEntity_00415AC5(CEntity* entity)
{
    CPed* player = g_PlayerEntity_0075752C;
    if (player->useable == entity) {
        CPed_SetUseable_004F8B20(player, nullptr);
    }
    uint32_t flags = entity->flags;
    if (!(flags & kEntityRemoved)) {
        CallThis<void>(VFUNC(entity, 0x48), entity);
        return 0;
    }
    if (flags & kEntityRemovalQueued) {
        entity->flags = flags & ~(uint32_t)kEntityRemovalQueued;
        return 0;
    }
    DestroyEntityManager_005E0150(entity);
    RemoveEntityFromTriggers_004EB9A0(entity);
    bool isLight = (entity->classFlags & kClassLightBits) == kClassLightBits;
    CallThis<void>(VFUNC(entity, 0x0), entity, (int32_t)1);
    if (isLight) {
        EntityShadowManager_ForceLightUpdate_005BE400(EntityShadowManager_GetInstance_00403076());
        CCoronas_t_RegisterLevelLights_005E9820();
    }
    return 1;
}

// Loads all entity type settings and resolves the references between them. Returns 0 when the
// type or collision file is missing.
// @fn 0x004EC430 eax()
extern "C" int32_t LoadAllTypeData_004EC430()
{
    LoadPhysicsTypeData_004EB610();
    LoadTextureAnims_004EBC30();
    LoadEntitySoundData_004EBD00();
    if (!LoadEntityTypeData_004EB350() || !LoadCollisionFile_004EBAD0()) {
        return 0;
    }
    g_SavedMemPhaseFlag_0076CEFC = g_MemPhaseFlag_006B324C;
    g_MemPhaseFlag_006B324C = 1;
    ResolveTypeData_004E93B0();
    g_MemPhaseFlag_006B324C = g_SavedMemPhaseFlag_0076CEFC;
    return 1;
}

// @fn 0x004EC530 eax(s0)
extern "C" CEntity* FindEntityByName_004EC530(const char* name)
{
    CEntity** found = EntityNameHash_t_Find_004EC480(&g_EntityNameHash_00757638, &name);
    return found ? *found : nullptr;
}

// Empties all buckets and frees their memory.
// @fn 0x004ECA60 void(ecx)
extern "C" void EntityNameHash_t_Clear_004ECA60(EntityNameHash_t* self)
{
    EntityNameBucket* bucket = (EntityNameBucket*)self;
    for (int32_t i = 0; i < kNumEntityNameBuckets; i++, bucket++) {
        EntityNameEntry* last = bucket->end;
        if (bucket->begin > last) {
            _invalid_parameter_noinfo_00618954();
        }
        EntityNameEntry* first = bucket->begin;
        if (first > bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        EntityNameIterator result;
        vector_t_Erase8_00539E60(bucket, &result, {bucket, first}, {bucket, last});

        EntityNameEntry* memory = bucket->begin;
        bucket->begin = nullptr;
        bucket->end = nullptr;
        bucket->capacityEnd = nullptr;
        if (memory) {
            Mem_Free_00580EF0(memory);
        }
    }
}

// Creates the entities of a level. On a fresh load the instance file is read and the resulting
// states are saved for later restarts; otherwise the saved states are used, which come from the
// save game when one is being loaded. Returns 0 when the file is missing.
// @fn 0x004ECAF0 eax(s0)
extern "C" int32_t InitLevelEntities_004ECAF0(int32_t isFreshLoad)
{
    uint8_t* map = (uint8_t*)Mem_Alloc_00580ED0(0x10);
    if (map) {
        // begin, end and capacity end of a vector
        AT(uint32_t, map, 0x4) = 0;
        AT(uint32_t, map, 0x8) = 0;
        AT(uint32_t, map, 0xC) = 0;
    }
    g_AttackAnimMap_00757550 = (AttackAnimMap_t*)map;
    RegisterAttackAnims_00512330((AttackAnimMap_t*)map);

    if (isFreshLoad) {
        g_InstFileLoaded_00757584 = 1;
        if (!ReadEntityInstFile_004E9000(g_InstFileName_0075964C)) {
            return 0;
        }
        LoadEntityInstances_004E9D70();
        g_RestoreEntityStates_0075754A = 0;
    } else {
        if (g_RestoreEntityStates_0075754A) {
            memcpy(g_EntityInstBuffer_0070C520, g_SaveProfile_007604B0 + 0xAD08, kEntityStateDataSize);
        }
        LoadEntityInstances_004E9D70();
    }
    EnvironmentalExecution_LinkAll_00536F00();
    LinkDoubleDoors_004EC550();
    InitHunters_004E90D0();
    UpdateAllAmbientLight_004EA420();
    NullStub_004E1150();
    if (isFreshLoad) {
        SaveEntityStates_004EC6A0(g_EntityInstBuffer_0070C520);
    }
    return 1;
}

// Takes an entity out of the name table, if it is in there.
// @fn 0x004ED190 void(s0)
extern "C" void UnregisterEntityName_004ED190(CEntity* entity)
{
    const char* name = entity->name;
    if (EntityNameHash_t_Find_004EC480(&g_EntityNameHash_00757638, &name)) {
        name = entity->name;
        EntityNameHash_t_Erase_004EC920(&g_EntityNameHash_00757638, &name);
        g_NumEntityNames_00757554--;
    }
}

// Creates the ghost effect of the entity on first use.
// @fn 0x004ED230 void(ecx)
extern "C" void COddEntity_EnsureEffect_004ED230(COddEntity* self)
{
    if (!self->renderEffect) {
        JitterEffect_t* effect = (JitterEffect_t*)Mem_Alloc_00580ED0(0x1C);
        self->renderEffect = effect ? JitterEffect_t_JitterEffect_t_005F7E70(effect, (word_t)self, 0) : nullptr;
    }
}

// @fn 0x004ED270 eax(ecx,s0:b)
extern "C" COddEntity* COddEntity_DeletingDtor_004ED270(COddEntity* self, uint8_t flags)
{
    COddEntity_Destructor_004ED210(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Draws the entity through the ghost effect. That effect draws the entity again several times and
// is marked active meanwhile, so those inner calls do the normal drawing.
// @fn 0x004ED2D0 void(ecx)
extern "C" void COddEntity_RenderWithJitter_004ED2D0(COddEntity* self)
{
    COddEntity_EnsureEffect_004ED230(self);
    JitterEffect_t* effect = (JitterEffect_t*)self->renderEffect;
    if (!effect->active) {
        JitterEffect_t_Render_005F7F20(effect);
    } else {
        CEntity_Render_004E5D90(self);
    }
}

// @fn 0x004ED340 eax(ecx,s0:b)
extern "C" CEntitySoundData* CEntitySoundData_DeletingDtor_004ED340(CEntitySoundData* self, uint8_t flags)
{
    self->vtable = (void**)vt_CEntitySoundData_0065C400;
    String_t_Dtor_005FDB40((String_t*)&self->name);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Reads a material name from the settings file and stores its id.
// @fn 0x004ED930 void(ecx,s0)
extern "C" void CTypeData_ReadMaterial_004ED930(CTypeData* self, CIniFileHandler* ini)
{
    char name[256];
    CIniFileHandler_ReadCString_0053B6F0(ini, name);
    self->material = MaterialManager_t_FromName_005BC760(name);
}

// Looks up a model by name, first in the global list and then in the level's own. Leaves *clump
// alone when the name is empty or unknown; the error text is made but never shown.
// @fn 0x004135C0 void(s0,s1)
extern "C" void LoadModel_004135C0(Clump_t** clump, const char* name)
{
    if (!name || !*name) {
        return;
    }
    ModelEntry_t* model = ModelList_t_FindByName_005BC2B0(&g_ModelList_006ECE38, name);
    if (!model) {
        model = ModelList_t_FindByName_005BC2B0(&g_LevelModels_007575B4, name);
    }
    if (model) {
        *clump = model->clump;
    } else {
        char message[152];
        sprintf(message, "Couldn't load model %s.", name);
    }
}

// @fn 0x004EEF10 void(ecx)
extern "C" void CPedTypeData_InitParse_004EEF10(CPedTypeData* self)
{
    Sub_005B6CE0((CTypeData*)self);
    AT(int32_t, self, 0x13EC) = 1;
}

// Sets the table that maps attack animations to attack types.
// @fn 0x004EF430 void(ecx,s0)
extern "C" void CPedTypeData_SetAttackAnimMap_004EF430(CPedTypeData* self, AttackAnimMap_t* map)
{
    AT(AttackAnimMap_t*, self, 0x13F4) = map;
}

// Returns the attack animation table, taking the shared one when none was set.
// @fn 0x004EF440 eax(ecx)
extern "C" AttackAnimMap_t* CPedTypeData_GetAttackAnimMap_004EF440(CPedTypeData* self)
{
    if (!AT(AttackAnimMap_t*, self, 0x13F4)) {
        AT(AttackAnimMap_t*, self, 0x13F4) = (AttackAnimMap_t*)Sub_004E9070();
    }
    return AT(AttackAnimMap_t*, self, 0x13F4);
}

// @fn 0x004EF460 void(ecx)
extern "C" void CPedHeadTypeData_InitParse_004EF460(CPedHeadTypeData* self)
{
    Sub_005B6CE0(self);
    AT(int32_t, self, 0x1DC) = 1;
}

// @fn 0x004EF750 void(ecx)
extern "C" void CUseableTypeData_InitParse_004EF750(CUseableTypeData* self)
{
    Sub_005B6CE0(self);
    self->numUseItems = 0;
}

// Frees the rest of the chain, then this link's name.
// @fn 0x004F2890 void(ecx)
extern "C" void TextureAnimLink_t_Destructor_004F2890(TextureAnimLink_t* self)
{
    TextureAnimLink_t* next = self->next;
    if (next) {
        TextureAnimLink_t_Destructor_004F2890(next);
        Mem_Free_00580EF0(next);
    }
    String_t_Dtor_005FDB40((String_t*)&self->name);
}

// @fn 0x004F28C0 void(ecx)
extern "C" void CTypeData_Destructor_004F28C0(CTypeData* self)
{
    TextureAnimLink_t* anims = self->textureAnims;
    self->vtable = (void**)vt_CTypeData_0065C40C;
    if (anims) {
        TextureAnimLink_t_Destructor_004F2890(anims);
        Mem_Free_00580EF0(anims);
    }
    String_t_Dtor_005FDB40((String_t*)&self->attachEntityToHelper);
    String_t_Dtor_005FDB40((String_t*)&self->attachEntityName);
    String_t_Dtor_005FDB40((String_t*)&self->explodePartModel);
    String_t_Dtor_005FDB40((String_t*)&self->explodedModel);
    String_t_Dtor_005FDB40((String_t*)&self->damageSpawn);
    String_t_Dtor_005FDB40((String_t*)&self->spawn);
    String_t_Dtor_005FDB40((String_t*)&self->animationBlock);
    String_t_Dtor_005FDB40((String_t*)&self->collisionData);
    String_t_Dtor_005FDB40((String_t*)&self->model);
    String_t_Dtor_005FDB40((String_t*)&self->name);
}

// @fn 0x004F54D0 eax(ecx,s0)
extern "C" CUseableTypeData* CUseableTypeData_Constructor_004F54D0(CUseableTypeData* self, word_t classId)
{
    CTypeData_Constructor_004ED3A0(self, classId);
    self->hotspotRadius = 2.0f;
    self->vtable = (void**)vt_CUseableTypeData_0065E6D8;
    self->useableClass = 0x23;
    self->focusRadius = 45.0f;
    self->useDelay = 0.0f;
    self->hotspotHorizDist = 0.0f;
    self->hotspotVertDist = 0.0f;
    String_t* useItems = &AT(String_t, self, 0x198);
    for (int32_t i = 0; i < 3; i++) {
        String_t_String_t_005FDA60(&useItems[i]);
    }
    self->numUseItems = 0;
    String_t_String_t_005FDA60((String_t*)&self->useableAnim);
    String_t_String_t_005FDA60((String_t*)&self->useableOffAnim);
    String_t_String_t_005FDA60((String_t*)&self->collectableAnim);
    self->mirrorUseableOffset = 0.0f;
    self->mustAlign = 0;
    self->interuptable = 0;
    self->windUp = 0;
    self->twoState = 0;
    self->multiple = 0;
    self->turnOffCollisions = 0;
    self->switchModel = 0;  // destroyWhenUsed is left unset
    self->mirrorUseable = false;
    return self;
}

// @fn 0x004F5B80 eax(ecx,s0:b)
extern "C" CUseableTypeData* CUseableTypeData_ScalarDeletingDtor_004F5B80(CUseableTypeData* self, uint8_t flags)
{
    CUseableTypeData_Destructor_004DFCF0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// @fn 0x004F5BA0 eax(ecx,s0:b)
extern "C" CCharacterTypeData* CCharacterTypeData_ScalarDeletingDtor_004F5BA0(CCharacterTypeData* self, uint8_t flags)
{
    String_t_Dtor_005FDB40((String_t*)&self->voice);
    CTypeData_Destructor_004F28C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Whether the character stands in shadow; never while the full light switch is on.
// @fn 0x00411EE7 eax(ecx)
extern "C" int32_t CCharacter_IsInShadow_00411EE7(CCharacter* self)
{
    return !g_LightningActive_00796136 && self->isInShadow != 0;
}

// Light on the character; 255 while the full light switch is on.
// @fn 0x004F6180 st0(ecx)
extern "C" float CCharacter_GetLightLevel_004F6180(CCharacter* self)
{
    // a function-level static, set up on the first call
    if (!(g_FullLightLevelGuard_00758680 & 1)) {
        g_FullLightLevelGuard_00758680 |= 1;
        g_FullLightLevel_0075867C = 255.0f;
    }
    return g_LightningActive_00796136 ? g_FullLightLevel_0075867C : self->lightLevel;
}
