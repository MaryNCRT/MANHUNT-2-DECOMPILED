// Level entity set-up: the collision grid, player models, the .ini passes for entity types,
// texture animations and entity sounds, the instance list and the entity name table.
#include "mh2/types.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CCharacterTypeData.h"
#include "mh2/classes/CDoor.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CEntitySoundData.h"
#include "mh2/classes/CHunterTypeData.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/CPedHeadTypeData.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CSlideDoorTypeData.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTrigger.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/EntityNameHash_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/TextureAnim_t.h"

struct EntityNameEntry {
    CEntity* entity;
    const char* name;
};

// One bucket of the entity name hash: a std::vector as MSVC 2005 lays it out.
struct EntityNameBucket {
    void* container;  // iterator debugging word, not used
    EntityNameEntry* begin;
    EntityNameEntry* end;
    EntityNameEntry* capacityEnd;
};
MH2_SIZE(EntityNameBucket, 0x10);

// Checked iterator of the same library.
struct EntityNameIterator {
    EntityNameBucket* owner;
    EntityNameEntry* position;
};

// The level's instance file: a count, the byte size of every record, then the records.
struct EntityInstFile {
    int32_t count;
    int32_t sizes[1];
};

enum { kNumEntityNameBuckets = 256 };
enum { kIniStringCapacity = 0x100 };
enum {
    kEntityForcedRender = 0x10,
    kEntityGridExcluded = 0x800,
    kEntityForceRenderRequested = 0x200000,  // keeps its forced-render bit when the others lose it
};
enum { kClassHelicopter = 0x181, kClassDoor = 0x60001, kClassTrigger = 0x400001 };
enum { kPlayerModelCash, kPlayerModelBunny, kPlayerModelMonkey, kPlayerModelPig };

extern "C" {
extern int32_t g_FrameCounter_00697ED4;
extern CIniFileHandler g_IniFileHandler_006ECD10;
extern EntityInstFile g_EntityInstBuffer_0070C520;
extern CEntity** g_EntityInstances_00757520;
extern uint32_t g_NumEntityInstances_00757524;
extern int32_t g_NumEntityNames_00757554;
extern char g_PlayerModelName_00757560[];
extern int32_t g_PlayerModel_00757580;
extern ModelList_t g_PlayerModels_007575A4;
extern ModelList_t g_LevelModels_007575B4;
extern PtrList_t g_EntitySoundData_007575C4;
extern PtrList_t g_StaticEntities_007575EC;
extern PtrList_t g_TypeDataList_00757604;
extern PtrList_t g_DynamicEntities_00757624;
extern EntityNameHash_t g_EntityNameHash_00757638;
extern String_t g_PathBuffer_00758638;
extern PtrList_t g_Collectables_00758640;
extern String_t g_PigTexturePath_0075952C;
extern String_t g_EntitySoundFileName_0075953C;
extern String_t g_EntityTypeFileName_0075957C;
extern String_t g_BunnyTexturePath_00759604;
extern String_t g_GlobalDataFolder_0075961C;
extern String_t g_PigModelPath_00759634;
extern String_t g_MonkeyModelPath_007596CC;
extern String_t g_TextureAnimFileName_00759784;
extern String_t g_MonkeyTexturePath_0075979C;
extern String_t g_BunnyModelPath_007597D4;
extern Camera_t* g_Camera_00789488;
extern CPlayer* g_Player_00789490;

void* Mem_Alloc_00580ED0(uint32_t size);
void Mem_Free_00580EF0(void* memory);
void _invalid_parameter_noinfo_00618954();

void* String_t_String_t_005FDA60(String_t* self);
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
void String_t_Dtor_005FDB40(String_t* self);
bool String_t_Equals_005FDA80(String_t* self, const char* other);
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
String_t* CStrId_t_SetString_005FDD60(String_t* self, const char* text);
String_t* ConcatStringCString_005FDEC0(String_t* result, const String_t* left, const char* right);
word_t ReturnArgument_005B6F40(word_t value);

// These fill in the string they are given and return it.
String_t* Paths_GetCashTexture_0053CE90(String_t* result);
String_t* Paths_GetCashModel_0053CE50(String_t* result);
String_t* Paths_GetCashName3_0053CED0(String_t* result);
String_t* Paths_GetLevelFolder_0053CF10();

bool CIniFileHandler_Open_0053BDE0(CIniFileHandler* self, const String_t* path, int32_t unused);
// @abi 0x0053B0A0 al(ecx,s0)
bool CIniFileHandler_ReadSectionHeader_0053B0A0(CIniFileHandler* self, String_t* name);
// @abi 0x0053B190 al(ecx,s0)
bool CIniFileHandler_ReadKey_0053B190(CIniFileHandler* self, String_t* key);
void CIniFileHandler_ReadString_0053B8F0(CIniFileHandler* self, void* string);
int32_t CIniFileHandler_ReadFloat_0053B260(CIniFileHandler* self, float* value);
void CIniFileHandler_ReadInt_0053B6D0(CIniFileHandler* self, int32_t* value);
void CIniFileHandler_Rewind_0053AF20(CIniFileHandler* self);
void CIniFileHandler_Close_0053AFA0(CIniFileHandler* self);

// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x004EBA80 void(ecx,s0)
void LinkedList_t_Remove_004EBA80(PtrList_t* self, PtrListNode_t* node);

// @abi 0x0057DE70 al(s0,s1,s2)
bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
word_t GetSectorMaskAt_005C3C90(word_t point);
// @abi 0x005C3BE0 eax(s0)
StreamedLevelSector* GetWorldSectorData_005C3BE0(int32_t sector);
// @abi 0x004E34D0 eax(ecx)
StreamedLevelSector* CEntity_FindSector_004E34D0(CEntity* self);
void CEntity_RemoveFromSector_004E7900(CEntity* self, StreamedLevelSector* sector, uint8_t removeFromGrid);
// @abi 0x004E2260 void(ecx,s0)
void CEntity_SetSector_004E2260(CEntity* self, StreamedLevelSector* sector);
// @abi 0x004E2620 void(s0,s1)
void GetEntityBoundingSphere_004E2620(CEntity* entity, CSphere_t* sphere);
// @abi 0x004E24B0 void(s0,s1,s2,s3,s4)
void Grid_GetCellRange_004E24B0(const Vec3* sphere, int32_t* minX, int32_t* minZ, int32_t* maxX, int32_t* maxZ);
void Grid_Remove_004E74C0(CEntity* entity);
// @abi 0x004E80A0 void(s0)
void Grid_Add_004E80A0(CEntity* entity);

void LoadLevelModels_004E8F80();
// @abi 0x005BC3D0 eax(ecx,s0,s1)
int32_t ModelList_t_Load_005BC3D0(ModelList_t* self, const char* texturePath, const char* modelPath);
void Sub_005BC270(ModelList_t* self);
// @abi 0x005B80D0 eax(ecx,s0)
int32_t Camera_t_BeginScene_005B80D0(Camera_t* self, int32_t clear);
void ClearCurrentCamera_005B7720();
ColArchetype_t* FindCollisionArchetype_004E9190(const char* name);
// Stores the size of the shapes, not a sphere, in its argument.
// @abi 0x004D0AD0 void(ecx,s0)
void ColArchetype_t_ComputeBoundingSphere_004D0AD0(ColArchetype_t* self, Vec4* size);

CTypeData* FindTypeData_00410435(const char* name);
// @abi 0x004E0900 eax(s0)
CTypeData* CreateTypeData_004E0900(String_t* className);
TextureAnim_t* FindTextureAnim_004E9860(const char* name);
CEntitySoundData* FindEntitySoundData_004E98A0(const char* name);
void* CreateEntitySoundData_004DFEE0(String_t* className);
// @abi 0x004ED990 al(ecx,s0)
bool CTypeData_ParseField_004ED990(CTypeData* self, String_t* key);
// @abi 0x004EEF20 al(ecx,s0)
bool CPedTypeData_ParseField_004EEF20(CPedTypeData* self, String_t* key);
int32_t ParseMeleeTraitType_00473E80(const char* name);
int32_t ParsePedType_00473EE0(const char* name);
int32_t ParsePedBodyType_00473F40(const char* name);

// @abi 0x004E9900 eax(s0,s1,s2:b)
CEntity* ParseEntityInstance_004E9900(const char* record, int32_t size, bool store);
void ClearStore_00523CE0();
void SetLastInstanceId_00523CF0(int32_t instanceIndex);
void CTrigger_RemoveEntity_00532FF0(CTrigger* self, CEntity* removed);
// @abi 0x0052C830 void(ecx,s0)
void CDoor_LinkAdjacentDoor_0052C830(CDoor* self, CDoor* other);

// @abi 0x00537A40 eax(s0)
int32_t HashString_00537A40(const char* const* text);
// @abi 0x00539E60 eax(ecx,s0,s1:2,s3:2)
EntityNameIterator* vector_t_Erase8_00539E60(EntityNameBucket* self, EntityNameIterator* result, EntityNameIterator first,
                                             EntityNameIterator last);
// @abi 0x007D21D0 void(ecx,s0)
void VectorPushBack8_007D21D0(EntityNameBucket* self, const EntityNameEntry* value);
CEntity* FindEntityByName_004EC530(const char* name);
// @abi 0x004E1D10 void(ecx,s0)
void CEntity_SetName_004E1D10(CEntity* self, const char* name);

bool TextureAnim_t_ParseField_004F2710(TextureAnim_t* self, String_t* key);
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

static void SetPathBuffer(const String_t* folder, const String_t* fileName)
{
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, folder);
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, fileName);
}

static const String_t* GlobalDataFolder()
{
    return (const String_t*)ReturnArgument_005B6F40((word_t)&g_GlobalDataFolder_0075961C);
}

static bool OpenPathBuffer()
{
    return CIniFileHandler_Open_0053BDE0(&g_IniFileHandler_006ECD10, &g_PathBuffer_00758638, 0);
}

static bool ReadSection(String_t* name)
{
    return CIniFileHandler_ReadSectionHeader_0053B0A0(&g_IniFileHandler_006ECD10, name);
}

static bool ReadKey(String_t* key)
{
    return CIniFileHandler_ReadKey_0053B190(&g_IniFileHandler_006ECD10, key);
}

// Reads the value of the current key into a string field.
static void ReadStringField(char** field)
{
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, field);
}

static void ReadFloatField(float* field)
{
    CIniFileHandler_ReadFloat_0053B260(&g_IniFileHandler_006ECD10, field);
}

static void CopyText(char* to, const char* from)
{
    while ((*to++ = *from++) != '\0') {
    }
}

// Byte size of an array for operator new[]; all ones when it overflows.
static uint32_t ArrayBytes(uint32_t count, uint32_t elementSize)
{
    uint64_t bytes = (uint64_t)count * elementSize;
    return (bytes >> 32) ? 0xFFFFFFFFu : (uint32_t)bytes;
}

static EntityNameBucket* BucketOf(EntityNameHash_t* hash, const char* const* name)
{
    int32_t value = HashString_00537A40(name);
    uint32_t magnitude = value < 0 ? 0u - (uint32_t)value : (uint32_t)value;
    return (EntityNameBucket*)hash + magnitude % kNumEntityNameBuckets;
}

// Moves an entity to other grid cells when its bounding sphere now covers a different range.
// @fn 0x004E81B0 void(s0)
extern "C" void Grid_Update_004E81B0(CEntity* entity)
{
    if (entity->flags & kEntityGridExcluded) {
        return;
    }
    CSphere_t sphere;
    memset(&sphere, 0, sizeof(sphere));
    GetEntityBoundingSphere_004E2620(entity, &sphere);

    int32_t minX, minZ, maxX, maxZ;
    Grid_GetCellRange_004E24B0(&sphere.centre, &minX, &minZ, &maxX, &maxZ);
    int32_t oldMinX, oldMinZ, oldMaxX, oldMaxZ;
    Grid_GetCellRange_004E24B0(&entity->gridSphereCentre, &oldMinX, &oldMinZ, &oldMaxX, &oldMaxZ);

    if (minX != oldMinX || maxX != oldMaxX || minZ != oldMinZ || maxZ != oldMaxZ) {
        Grid_Remove_004E74C0(entity);
        Grid_Add_004E80A0(entity);
    }
}

// Finds the level sector and grid cells of an entity again after it has moved. A helicopter
// outside every sector uses that of the player.
// @fn 0x004E8280 void(ecx)
extern "C" void CEntity_UpdateSectorAndGrid_004E8280(CEntity* self)
{
    Frame_t* frame = ((Clump_t*)self->clump)->rootFrame;
    if (Vec4NearlyEqual_0057DE70((const Vec4*)&self->lastPosition, (const Vec4*)frame->local.m[3], 1e-5f)) {
        return;
    }
    if (self->classFlags == kClassHelicopter) {
        self->visibleSector = nullptr;
    } else {
        self->visibleSector = (void*)GetSectorMaskAt_005C3C90((word_t)&self->boundCentre);
    }

    StreamedLevelSector* sector = CEntity_FindSector_004E34D0(self);
    int32_t sectorIndex = -1;
    if (sector) {
        sectorIndex = sector->sectorIndex;
    } else if (self->classFlags == kClassHelicopter) {
        sectorIndex = g_Player_00789490->sectorId;
        if (sectorIndex >= 0) {
            sector = GetWorldSectorData_005C3BE0(sectorIndex);
        }
    }

    int32_t oldIndex = self->sectorId;
    if (sectorIndex != oldIndex) {
        if (oldIndex >= 0) {
            CEntity_RemoveFromSector_004E7900(self, GetWorldSectorData_005C3BE0(oldIndex), 0);
        }
        if (sector) {
            CEntity_SetSector_004E2260(self, sector);
        }
    }
    Grid_Update_004E81B0(self);
}

// Loads the textures and models of the chosen player character and notes its model name.
// With an unknown number the paths stay uninitialised, as in the original.
// @fn 0x004E8D30 void(s0)
extern "C" void LoadPlayerModels_004E8D30(uint32_t playerModel)
{
    char textureSource[80];
    char modelSource[80];
    switch (playerModel) {
    case kPlayerModelCash: {
        String_t unused;
        Paths_GetCashTexture_0053CE90(&unused);
        String_t_Dtor_005FDB40(&unused);

        String_t texture;
        CopyText(textureSource, Paths_GetCashTexture_0053CE90(&texture)->text);
        String_t_Dtor_005FDB40(&texture);

        String_t model;
        CopyText(modelSource, Paths_GetCashModel_0053CE50(&model)->text);
        String_t_Dtor_005FDB40(&model);

        String_t name;
        CopyText(g_PlayerModelName_00757560, Paths_GetCashName3_0053CED0(&name)->text);
        String_t_Dtor_005FDB40(&name);
        break;
    }
    case kPlayerModelBunny:
        CopyText(textureSource, g_BunnyTexturePath_00759604.text);
        CopyText(modelSource, g_BunnyModelPath_007597D4.text);
        CopyText(g_PlayerModelName_00757560, "Bun_Bod_P");
        break;
    case kPlayerModelMonkey:
        CopyText(textureSource, g_MonkeyTexturePath_0075979C.text);
        CopyText(modelSource, g_MonkeyModelPath_007596CC.text);
        CopyText(g_PlayerModelName_00757560, "Monkey_Player");
        break;
    case kPlayerModelPig:
        CopyText(textureSource, g_PigTexturePath_0075952C.text);
        CopyText(modelSource, g_PigModelPath_00759634.text);
        CopyText(g_PlayerModelName_00757560, "Pig_Bod_P");
        break;
    }

    char texturePath[80];
    char modelPath[80];
    sprintf(texturePath, "%s", textureSource);
    sprintf(modelPath, "%s", modelSource);
    ModelList_t_Load_005BC3D0(&g_PlayerModels_007575A4, texturePath, modelPath);
}

// Loads the level and player models, then lets every entity type look up its model and its
// collision shapes. The camera's clip planes are moved far away while that happens.
// @fn 0x004E93B0 void()
extern "C" void ResolveTypeData_004E93B0()
{
    LoadLevelModels_004E8F80();
    LoadPlayerModels_004E8D30((uint32_t)g_PlayerModel_00757580);
    Sub_005BC270(&g_LevelModels_007575B4);
    Sub_005BC270(&g_PlayerModels_007575A4);

    PtrList_t* list = &g_TypeDataList_00757604;
    list->cursor = list->head;
    float nearClip = g_Camera_00789488->nearClip;
    float farClip = g_Camera_00789488->farClip;
    g_Camera_00789488->nearClip = 2000.0f;
    g_Camera_00789488->farClip = 2001.0f;

    if (Camera_t_BeginScene_005B80D0(g_Camera_00789488, 1)) {
        for (CTypeData* typeData = NextItem<CTypeData>(list); typeData; typeData = NextItem<CTypeData>(list)) {
            CallThis<void>(VFUNC(typeData, 0x10), typeData);
            if (typeData->collisionDataLen == 0 || !typeData->collisionData) {
                continue;
            }
            ColArchetype_t* archetype = FindCollisionArchetype_004E9190(typeData->collisionData);
            typeData->colArchetype = archetype;
            if (!archetype) {
                continue;
            }
            Vec4 size;
            ColArchetype_t_ComputeBoundingSphere_004D0AD0(archetype, &size);
            AT(Vec4, typeData, 0x40) = size;
            if ((typeData->classId & kClassDoor) == kClassDoor) {
                AT(float, typeData, 0x40) += AT(float, typeData, 0x40);
            }
        }
        ClearCurrentCamera_005B7720();
    }

    g_Camera_00789488->nearClip = nearClip;
    g_Camera_00789488->farClip = farClip;
    Sub_005BC270(&g_LevelModels_007575B4);
    Sub_005BC270(&g_PlayerModels_007575A4);
}

// Second pass over the entity type file: reads the fields of every record into its type data.
// @fn 0x004E96B0 void(s0:b)
extern "C" void LoadEntityTypeDataFields_004E96B0(bool alreadyOpen)
{
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, kIniStringCapacity);
    String_t_String_t_005FDDF0(&key, kIniStringCapacity);

    SetPathBuffer(Paths_GetLevelFolder_0053CF10(), &g_EntityTypeFileName_0075957C);
    if (!alreadyOpen) {
        OpenPathBuffer();
    }
    while (ReadSection(&section)) {
        if (String_t_Equals_005FDA80(&section, "dummy") || String_t_Equals_005FDA80(&section, "AIReactions")) {
            continue;
        }
        CTypeData* typeData = FindTypeData_00410435(section.text);
        CallThis<void>(VFUNC(typeData, 0x8), typeData);
        while (ReadKey(&key)) {
            if (!CallThis<bool>(VFUNC(typeData, 0x4), typeData, &key)) {
                char message[80];  // built but never shown
                sprintf(message, "Unrecognised field %s in EntityTypeData", key.text);
            }
        }
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Creates all entities of the instance file and fills the table of entities by instance number.
// @fn 0x004E9D70 void()
extern "C" void LoadEntityInstances_004E9D70()
{
    int32_t count = g_EntityInstBuffer_0070C520.count;
    int32_t* sizes = (int32_t*)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)count, sizeof(int32_t)));
    g_EntityInstances_00757520 = (CEntity**)Mem_Alloc_00580ED0(ArrayBytes((uint32_t)count, sizeof(CEntity*)));
    g_NumEntityInstances_00757524 = (uint32_t)count;

    const int32_t* source = g_EntityInstBuffer_0070C520.sizes;
    for (int32_t i = 0; i < count; i++) {
        sizes[i] = *source++;
    }
    const char* record = (const char*)source;

    ClearStore_00523CE0();
    for (int32_t i = 0; i < count; i++) {
        g_EntityInstances_00757520[i] = nullptr;
        CEntity* entity = ParseEntityInstance_004E9900(record, sizes[i], true);
        if (entity) {
            g_EntityInstances_00757520[i] = entity;
            entity->instanceIndex = i;
        } else {
            SetLastInstanceId_00523CF0(i);
        }
        record += sizes[i];
    }
    Mem_Free_00580EF0(sizes);
}

static void SetForcedRender(PtrList_t* list, bool forced)
{
    for (CEntity* entity = FirstItem<CEntity>(list); entity; entity = NextItem<CEntity>(list)) {
        if (forced) {
            entity->flags |= kEntityForcedRender;
            entity->forcedRenderFrame = g_FrameCounter_00697ED4;
        } else if (!(entity->flags & kEntityForceRenderRequested)) {
            entity->flags &= ~(uint32_t)kEntityForcedRender;
        }
    }
}

// Forces every entity to be drawn, or ends that again.
// @fn 0x004EA510 void(s0:b)
extern "C" void SetAllForcedRender_004EA510(bool forced)
{
    SetForcedRender(&g_DynamicEntities_00757624, forced);
    SetForcedRender(&g_StaticEntities_007575EC, forced);
}

// Loads the entity type file: one pass creates a record per section from its CLASS line, a second
// reads the fields. Returns 0 when the file is missing.
// @fn 0x004EB350 eax()
extern "C" int32_t LoadEntityTypeData_004EB350()
{
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, kIniStringCapacity);
    String_t_String_t_005FDDF0(&key, kIniStringCapacity);

    SetPathBuffer(Paths_GetLevelFolder_0053CF10(), &g_EntityTypeFileName_0075957C);
    if (!OpenPathBuffer()) {
        String_t_Dtor_005FDB40(&key);
        String_t_Dtor_005FDB40(&section);
        return 0;
    }

    if (ReadSection(&section)) {
        // Never initialised in the source: a bad record adds the previous one again, and a bad first
        // record adds whatever the register held, which is the section's text.
        CTypeData* typeData = (CTypeData*)section.text;
        do {
            if (String_t_Equals_005FDA80(&section, "dummy") || String_t_Equals_005FDA80(&section, "AIReactions")) {
                continue;
            }
            ReadKey(&key);
            if (String_t_Equals_005FDA80(&key, "CLASS")) {
                CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &key);
                typeData = CreateTypeData_004E0900(&key);
            } else {
                char message[80];  // built but never shown
                sprintf(message, "Invalid record : %s \n", section.text);
            }
            String_t_AssignString_005FDD40((String_t*)&typeData->name, &section);
            PtrList_t_PushFront_00556F10(&g_TypeDataList_00757604, typeData);
        } while (ReadSection(&section));
    }

    CIniFileHandler_Rewind_0053AF20(&g_IniFileHandler_006ECD10);
    LoadEntityTypeDataFields_004E96B0(true);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
    return 1;
}

// Second pass over the texture animation file: reads the fields of every record.
// @fn 0x004EB760 void(s0:b)
extern "C" void LoadTextureAnimFields_004EB760(bool alreadyOpen)
{
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, kIniStringCapacity);
    String_t_String_t_005FDDF0(&key, kIniStringCapacity);

    SetPathBuffer(GlobalDataFolder(), &g_TextureAnimFileName_00759784);
    if (!alreadyOpen) {
        OpenPathBuffer();
    }
    while (ReadSection(&section)) {
        TextureAnim_t* anim = FindTextureAnim_004E9860(section.text);
        while (ReadKey(&key)) {
            if (!TextureAnim_t_ParseField_004F2710(anim, &key)) {
                char message[80];  // built but never shown
                sprintf(message, "Unrecognised field %s in TextureAnim", key.text);
            }
        }
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Second pass over the entity sound file: reads the fields of every record.
// @fn 0x004EB880 void(s0:b)
extern "C" void LoadEntitySoundDataFields_004EB880(bool alreadyOpen)
{
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, kIniStringCapacity);
    String_t_String_t_005FDDF0(&key, kIniStringCapacity);

    SetPathBuffer(GlobalDataFolder(), &g_EntitySoundFileName_0075953C);
    if (!alreadyOpen) {
        OpenPathBuffer();
    }
    while (ReadSection(&section)) {
        CEntitySoundData* soundData = FindEntitySoundData_004E98A0(section.text);
        while (ReadKey(&key)) {
            if (!CallThis<bool>(VFUNC(soundData, 0x4), soundData, &key)) {
                char message[80];  // built but never shown
                sprintf(message, "Unrecognised field %s in EntityStateSounds", key.text);
            }
        }
    }
    CIniFileHandler_Close_0053AFA0(&g_IniFileHandler_006ECD10);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

static void RemoveFromTriggersOf(PtrList_t* list, CEntity* removed)
{
    for (PtrListNode_t* node = list->head; node; node = node->next) {
        CEntity* entity = (CEntity*)node->data;
        if ((entity->classFlags & kClassTrigger) == kClassTrigger) {
            CTrigger_RemoveEntity_00532FF0((CTrigger*)entity, removed);
        }
    }
}

// Makes every trigger forget an entity that is about to be deleted.
// @fn 0x004EB9A0 void(s0)
extern "C" void RemoveEntityFromTriggers_004EB9A0(CEntity* entity)
{
    RemoveFromTriggersOf(&g_DynamicEntities_00757624, entity);
    RemoveFromTriggersOf(&g_StaticEntities_007575EC, entity);
    RemoveFromTriggersOf(&g_Collectables_00758640, entity);
}

// Loads the entity sound file: one pass creates a record per section from its TYPE line, a second
// reads the fields.
// @fn 0x004EBD00 void()
extern "C" void LoadEntitySoundData_004EBD00()
{
    String_t section;
    String_t key;
    String_t_String_t_005FDDF0(&section, kIniStringCapacity);
    String_t_String_t_005FDDF0(&key, kIniStringCapacity);

    SetPathBuffer(GlobalDataFolder(), &g_EntitySoundFileName_0075953C);
    OpenPathBuffer();

    if (ReadSection(&section)) {
        // Never initialised in the source; the register holds the key's text at this point.
        CEntitySoundData* soundData = (CEntitySoundData*)key.text;
        do {
            ReadKey(&key);
            if (String_t_Equals_005FDA80(&key, "TYPE")) {
                CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &key);
                soundData = (CEntitySoundData*)CreateEntitySoundData_004DFEE0(&key);
            } else {
                char message[80];  // built but never shown
                sprintf(message, "Invalid entity sound record : %s \n", section.text);
            }
            CStrId_t_SetString_005FDD60((String_t*)&soundData->name, section.text);
            PtrList_t_PushFront_00556F10(&g_EntitySoundData_007575C4, soundData);
        } while (ReadSection(&section));
    }

    CIniFileHandler_Rewind_0053AF20(&g_IniFileHandler_006ECD10);
    LoadEntitySoundDataFields_004EB880(true);
    String_t_Dtor_005FDB40(&key);
    String_t_Dtor_005FDB40(&section);
}

// Finds the entry with a name in its bucket, or null. The range checks are those of the checked
// iterators the original was built with.
static EntityNameEntry* FindInBucket(EntityNameBucket* bucket, const char* const* name)
{
    EntityNameEntry* entry = bucket->begin;
    if (entry > bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;;) {
        EntityNameEntry* end = bucket->end;
        if (bucket->begin > end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry == end) {
            return nullptr;
        }
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (strcmp(entry->name, *name) == 0) {
            return entry;
        }
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        entry++;
    }
}

// Returns the entry of a name (its first word is the entity), or null.
// @fn 0x004EC480 eax(ecx,s0)
extern "C" EntityNameEntry* EntityNameHash_t_Find_004EC480(EntityNameHash_t* self, const char* const* name)
{
    EntityNameBucket* bucket = BucketOf(self, name);
    EntityNameEntry* entry = FindInBucket(bucket, name);
    if (entry && entry >= bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    return entry;
}

// Connects the doors that name each other as neighbours (double doors).
// @fn 0x004EC550 void()
extern "C" void LinkDoubleDoors_004EC550()
{
    PtrList_t doors = {};
    PtrList_t otherDoors = {};
    for (uint32_t i = 0; i < g_NumEntityInstances_00757524; i++) {
        CEntity* entity = g_EntityInstances_00757520[i];
        if (entity && entity->classFlags == kClassDoor) {
            PtrList_t_PushFront_00556F10(&doors, entity);
            PtrList_t_PushFront_00556F10(&otherDoors, g_EntityInstances_00757520[i]);
        }
    }

    for (PtrListNode_t* node = doors.head; node && node->data; node = node->next) {
        CDoor* door = (CDoor*)node->data;
        PtrListNode_t* otherNode = otherDoors.head;
        while (otherNode && otherNode->data) {
            CDoor* other = (CDoor*)otherNode->data;
            otherNode = otherNode->next;
            if (String_t_Equals_005FDA80((String_t*)&door->adjacentDoorName, other->name)) {
                CDoor_LinkAdjacentDoor_0052C830(door, other);
            }
        }
    }

    otherDoors.cursor = otherDoors.head;
    while (otherDoors.head) {
        LinkedList_t_Remove_004EBA80(&otherDoors, otherDoors.head);
    }
    doors.cursor = doors.head;
    while (doors.head) {
        LinkedList_t_Remove_004EBA80(&doors, doors.head);
    }
}

// Removes the entry of a name; an emptied bucket gives its memory back.
// @fn 0x004EC920 void(ecx,s0)
extern "C" void EntityNameHash_t_Erase_004EC920(EntityNameHash_t* self, const char* const* name)
{
    EntityNameBucket* bucket = BucketOf(self, name);
    EntityNameEntry* entry = FindInBucket(bucket, name);
    if (!entry) {
        return;
    }
    EntityNameEntry* oldEnd = bucket->end;
    for (EntityNameEntry* from = entry + 1; from != oldEnd; from++) {
        from[-1] = *from;
    }
    bucket->end--;

    EntityNameEntry* begin = bucket->begin;
    EntityNameEntry* end = bucket->end;
    if (begin && end - begin != 0) {
        return;
    }
    if (begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    EntityNameEntry* first = bucket->begin;
    if (first > bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    EntityNameIterator result;
    vector_t_Erase8_00539E60(bucket, &result, {bucket, first}, {bucket, end});

    EntityNameEntry* memory = bucket->begin;
    bucket->begin = nullptr;
    bucket->end = nullptr;
    bucket->capacityEnd = nullptr;
    if (memory) {
        Mem_Free_00580EF0(memory);
    }
}

// Puts an entity into the name table. While another entity has the same name, "x9" is added to it.
// @fn 0x004ED0D0 void(s0)
extern "C" void RegisterEntityName_004ED0D0(CEntity* entity)
{
    const char* name = entity->name;
    EntityNameEntry* found = EntityNameHash_t_Find_004EC480(&g_EntityNameHash_00757638, &name);
    if (found && found->entity == entity) {
        return;
    }
    for (;;) {
        CEntity* holder = FindEntityByName_004EC530(entity->name);
        if (!holder || holder == entity) {
            break;
        }
        String_t newName;
        ConcatStringCString_005FDEC0(&newName, (const String_t*)&entity->name, "x9");
        CEntity_SetName_004E1D10(entity, newName.text);
        String_t_Dtor_005FDB40(&newName);
    }

    name = entity->name;
    EntityNameEntry entry = {entity, name};
    VectorPushBack8_007D21D0(BucketOf(&g_EntityNameHash_00757638, &name), &entry);
    g_NumEntityNames_00757554++;
}

// Reads one line of a sliding door record; true when the key is known.
// @fn 0x004EEC10 al(ecx,s0)
extern "C" bool CSlideDoorTypeData_ParseField_004EEC10(CSlideDoorTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "SLIDE_AXIS")) {
        String_t axis;
        String_t_String_t_005FDA60(&axis);
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &axis);
        if (String_t_Equals_005FDA80(&axis, "X_AXIS")) {
            self->slideAxis = 0;
        } else if (String_t_Equals_005FDA80(&axis, "Y_AXIS")) {
            self->slideAxis = 1;
        } else if (String_t_Equals_005FDA80(&axis, "Z_AXIS")) {
            self->slideAxis = 2;
        } else {
            char message[80];  // built but never shown
            sprintf(message, "Unrecognised slide door axis type %s", axis.text);
        }
        String_t_Dtor_005FDB40(&axis);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "OPEN_DISTANCE")) {
        ReadFloatField(&self->openDistance);
        return true;
    }
    return CTypeData_ParseField_004ED990(self, key);
}

// Reads the value of the current key and turns it into a number.
static int32_t ReadEnum(int32_t (*parse)(const char* name))
{
    String_t value;
    String_t_String_t_005FDA60(&value);
    CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &value);
    int32_t number = parse(value.text);
    String_t_Dtor_005FDB40(&value);
    return number;
}

// Reads one line of a character record; true when the key is known.
// @fn 0x004EED90 al(ecx,s0)
extern "C" bool CCharacterTypeData_ParseField_004EED90(CCharacterTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "MAX_HEALTH")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &self->maxHealth);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MELEE_TYPE")) {
        self->meleeType = ReadEnum(ParseMeleeTraitType_00473E80);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "TRAIT_TYPE")) {
        self->traitType = ReadEnum(ParsePedType_00473EE0);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "BODY_TYPE")) {
        self->bodyType = ReadEnum(ParsePedBodyType_00473F40);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "VOICE")) {
        String_t voice;
        String_t_String_t_005FDA60(&voice);
        CIniFileHandler_ReadString_0053B8F0(&g_IniFileHandler_006ECD10, &voice);
        String_t_AssignString_005FDD40((String_t*)&self->voice, &voice);
        String_t_Dtor_005FDB40(&voice);
        return true;
    }
    return CTypeData_ParseField_004ED990(self, key);
}

// Reads one line of a head record; true when the key is known.
// @fn 0x004EF470 al(ecx,s0)
extern "C" bool CPedHeadTypeData_ParseField_004EF470(CPedHeadTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "LOW_LOD_MODEL")) {
        ReadStringField(&self->lowLodModel);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MASK")) {
        ReadStringField(&self->mask);
        if (self->maskSelection == 0) {
            self->maskSelection = 1;
        }
        return true;
    }
    if (String_t_Equals_005FDA80(key, "MASK_SELECTION")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &self->maskSelection);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODEABLE")) {
        self->explodeable = 1;
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_BIT_MODEL_1")) {
        ReadStringField(&self->explodeBitModel1);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_BIT_MODEL_2")) {
        ReadStringField(&self->explodeBitModel2);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_BIT_MODEL_3")) {
        ReadStringField(&self->explodeBitModel3);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXPLODE_BIT_MODEL_4")) {
        ReadStringField(&self->explodeBitModel4);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SKIN_TEX")) {
        return true;  // accepted, but the value is not read
    }
    return CTypeData_ParseField_004ED990(self, key);
}

// Reads one line of a hunter record; true when the key is known.
// @fn 0x004EF5F0 al(ecx,s0)
extern "C" bool CHunterTypeData_ParseField_004EF5F0(CHunterTypeData* self, String_t* key)
{
    if (String_t_Equals_005FDA80(key, "LEADER")) {
        ReadStringField(&self->leader);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "SWING_PAUSE")) {
        ReadFloatField(&self->swingPause);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HIT_ACCURACY")) {
        ReadFloatField(&self->hitAccuracy);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "BLOCK_ACCURACY")) {
        ReadFloatField(&self->blockAccuracy);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "HIDE_HEALTH")) {
        ReadFloatField(&self->hideHealth);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GRAPPLE_ME_TIME")) {
        ReadFloatField(&self->grappleMeTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "GRAPPLE_YOU_TIME")) {
        ReadFloatField(&self->grappleYouTime);
        return true;
    }
    if (String_t_Equals_005FDA80(key, "EXECUTIONS_FAIL")) {
        *(bool*)&self->executionsFail = true;  // only the low byte is written
        return true;
    }
    return CPedTypeData_ParseField_004EEF20(self, key);
}

// Reads one line of a texture animation record; false when the key is unknown.
// @fn 0x004F2710 al(ecx,s0)
extern "C" bool TextureAnim_t_ParseField_004F2710(TextureAnim_t* self, String_t* key)
{
    String_t unused;
    String_t_String_t_005FDA60(&unused);
    bool known = true;
    if (String_t_Equals_005FDA80(key, "DELAY")) {
        ReadFloatField(&self->delay);
    } else if (String_t_Equals_005FDA80(key, "STEP_X")) {
        ReadFloatField(&self->stepX);
    } else if (String_t_Equals_005FDA80(key, "STEP_Y")) {
        ReadFloatField(&self->stepY);
    } else if (String_t_Equals_005FDA80(key, "PINGPONG")) {
        CIniFileHandler_ReadInt_0053B6D0(&g_IniFileHandler_006ECD10, &self->pingpong);
    } else if (String_t_Equals_005FDA80(key, "RANDOM_OFFSET")) {
        self->randomOffset = 1;
    } else {
        // Built but never shown. The original passes the whole string object, so its length word
        // travels along as an extra argument that nothing reads.
        char message[80];
        sprintf(message, "Unrecognised type data .ini label : %s \n", key->text);
        known = false;
    }
    String_t_Dtor_005FDB40(&unused);
    return known;
}
