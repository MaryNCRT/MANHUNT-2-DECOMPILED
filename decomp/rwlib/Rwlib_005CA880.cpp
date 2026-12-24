// The render library's texture and clump loading, and the BSP world: its materials, sectors,
// areas with their visibility, light list and clean-up.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/BspTriangleCheck_t.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/ChunkHeader_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MaterialAuxMap_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/WorldAreaNode_t.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"

// ---- Types ------------------------------------------------------------------------------------

// MSVC 2005 std::vector and its checked iterator.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};
template <class T> struct StdVectorIterator {
    void* container;
    T* position;
};

// Node of the circular list walked by ModelList_t_ForAllClumps; the list itself is the end marker.
struct ClumpListNode {
    ClumpListNode* next;
    ClumpListNode* prev;
    void* clump;
};

enum { kFormatA8R8G8B8 = 0x15, kFormatDxt1 = 0x31545844, kFormatDxt3 = 0x33545844, kFormatDxt5 = 0x35545844 };
enum { kNodeTypeArea = 0x29A };  // a world whose root node has this type is split into areas
enum { kMaxAreas = 32 };
enum { kNumMaterialAuxBuckets = 4 };
enum { kNumCheckTriangles = 100 };

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern uint8_t* g_GameApp_0079E700;  // +0xC: the platform object (CPCPlatform)
extern const char* g_LevelName_007895E4;
extern TextureDictionary_t* g_SharedTexDictionary_0078B2B0;
extern Camera_t* g_WorldCamera_0078B218;
extern uint32_t g_VisibleAreaMasks_0078B220[kMaxAreas];  // per area, one bit for every area seen from it
extern word_t g_SunlightType_0078B2A0;
extern uint8_t g_SunlightCreated_0078B2A4;
extern StdVector<Light_t*> g_StaticLights_0078C71C;
extern StdVector<Light_t*> g_DynamicLights_0078C72C;
extern int32_t g_LightsChanged_00788BE0;
extern FixedPool_t g_AtomicPool_0077D680;
extern FixedPool_t g_ClumpPool_0077E8D4;
extern FixedPool_t g_FramePool_00788BC4;
extern MaterialAuxMap_t g_MaterialAuxMap_00788C00;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x007D0540 void(ecx,s0,s1,s2,s3)
void VectorInsert4_007D0540(StdVector<Light_t*>* self, StdVectorIterator<Light_t*>* result, StdVector<Light_t*>* container,
                            Light_t** position, Light_t* const* value);

// @abi 0x0053CB60 eax(s0,s1,s2)
void* LoadFileWithHeader_0053CB60(const char* fileName, ChunkHeader_t* header, void* allocator);
// @abi 0x00401140 void(s0,s1)
void ChunkHeader_t_ResolveChunk_00401140(ChunkHeader_t* header, void* data);
// Returns the root object of a resolved chunk.
// @abi 0x00401200 eax(s0,s1)
void* Sub_00401200(ChunkHeader_t* header, void* data);

// @abi 0x005CA810 al(ecx)
bool Texture_t_DestroyRaster_005CA810(Texture_t* self);
// @abi 0x005CA4E0 void(ecx,s0,s1)
void TextureDictionary_t_ForAllTextures_005CA4E0(TextureDictionary_t* self, void* callback, void* data);
// @abi 0x005CA550 al(s0,s1)
bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t unused);
void Texture_t_ClearMaskNameCB_005CBCF0();
void Texture_t_CreateD3DTextureCB_005CBDA0();

// @abi 0x005BBCB0 void(ecx)
void Clump_t_InstanceAtomics_005BBCB0(Clump_t* self);
// @abi 0x005C07A0 eax(ecx)
void* Frame_t_GetName_005C07A0(Frame_t* self);
// @abi 0x005C07B0 void(ecx,s0)
void Frame_t_SetName_005C07B0(Frame_t* self, const char* name);
// @abi 0x00556F10 eax(ecx,s0)
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
// @abi 0x005BC510 void(ecx,s0,s1)
void ModelList_t_ForAllClumps_005BC510(ClumpListNode* self, void* callback, void* data);

// @abi 0x005C2E30 eax(ecx,s0)
Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index);
// @abi 0x005CCC30 al(s0,s1,s2,s3)
bool World_t_ForSectorsOnLineRecurse_005CCC30(void* node, void* line, void* callback, void* data);
// @abi 0x005CCEE0 al(s0,s1,s2,s3)
bool World_t_ForSectorsInSphereRecurse_005CCEE0(void* node, void* sphere, void* callback, void* data);
// @abi 0x005CD190 void(ecx,s0)
void World_t_CollectVisibleSectors_005CD190(World_t* self, void* node);
// @abi 0x005CC4F0 eax(ecx,s0,s1,s2)
int32_t World_t_ForAllSectors_005CC4F0(World_t* self, void* callback, void* data, word_t a3);
void World_t_DestroySectorCB_005CC200();
void ReturnFalse_005D13C0();
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);

// @abi 0x00607310 eax(ecx)
word_t Mesh_t_CreateBuffers_00607310(void* mesh);
// @abi 0x00607540 void(ecx)
void Mesh_t_ReleaseBuffers_00607540(void* mesh);
// Draws the mesh with the given materials.
// @abi 0x00607610 void(ecx,s0,s1)
void Mesh_t_RenderWorldSector_00607610(void* mesh, MaterialList_t* materials, int32_t a2);
}

// The first area of a world that is split into areas, otherwise null.
static WorldAreaNode_t* FirstArea(const World_t* world)
{
    WorldAreaNode_t* root = (WorldAreaNode_t*)world->rootNode;
    return root->type == kNodeTypeArea ? root : nullptr;
}

// Bit of an area in the visibility masks.
static uint32_t AreaBit(uint32_t areaId)
{
    return 1u << (areaId & 31);
}

// Resets the platform's clock (CPCPlatform_ResetTime), as done around long loads.
static void ResetPlatformTime()
{
    void* platform = AT(void*, g_GameApp_0079E700, 0xC);
    CallThis<void>(VFUNC(platform, 0x10), platform);
}

// ---- Textures ---------------------------------------------------------------------------------

// Frees the raster and unlinks the texture from its dictionary.
// @fn 0x005CA880 void(ecx)
extern "C" void Texture_t_Destruct_005CA880(Texture_t* self)
{
    Texture_t_DestroyRaster_005CA810(self);
    if (self->next) {
        self->next->prev = self->prev;
        self->prev->next = self->next;
        self->next = nullptr;
    }
}

// Bytes per 4x4 block of a compressed format, 0 for a format it does not know.
// @fn 0x005CBD10 eax(s0)
extern "C" int32_t Texture_t_GetDxtBlockSize_005CBD10(int32_t format)
{
    if (format == kFormatDxt1) {
        return 8;
    }
    if (format == kFormatDxt3) {
        return 16;
    }
    return format == kFormatDxt5 ? 16 : 0;
}

// Size in bytes of one mip level.
// @fn 0x005CBD50 eax(s0,s1,s2)
extern "C" int32_t Texture_t_GetMipSize_005CBD50(int32_t width, int32_t height, int32_t format)
{
    if (format == kFormatA8R8G8B8) {
        return width * height * 4;
    }
    int32_t blockSize = Texture_t_GetDxtBlockSize_005CBD10(format);
    return blockSize * ((width + 3) / 4) * ((height + 3) / 4);
}

// Loads a texture dictionary file ('TCDT', version 1) and creates its D3D textures.
// The original does not check whether the file could be read.
// @fn 0x005CBF20 eax(s0,s1)
extern "C" TextureDictionary_t* TextureDictionary_t_Load_005CBF20(const char* fileName, void* allocator)
{
    ChunkHeader_t header;
    void* data = LoadFileWithHeader_0053CB60(fileName, &header, allocator);
    ChunkHeader_t_ResolveChunk_00401140(&header, data);
    TextureDictionary_t* dictionary = (TextureDictionary_t*)Sub_00401200(&header, data);
    if (!dictionary) {
        return nullptr;
    }
    TextureDictionary_t_ForAllTextures_005CA4E0(dictionary, (void*)&Texture_t_ClearMaskNameCB_005CBCF0, nullptr);
    TextureDictionary_t_ForAllTextures_005CA4E0(dictionary, (void*)&Texture_t_CreateD3DTextureCB_005CBDA0, nullptr);
    return dictionary;
}

// @fn 0x005CC220 eax(s0)
extern "C" TextureDictionary_t* TextureDictionary_t_LoadWithFlush_005CC220(const char* fileName)
{
    ResetPlatformTime();
    return TextureDictionary_t_Load_005CBF20(fileName, nullptr);
}

// ---- Clumps -----------------------------------------------------------------------------------

// Prepares a freshly loaded clump and puts it in the list. An unnamed root frame takes the name
// of its first child. Returns the clump, or null (which stops the walk) if it could not be added.
// @fn 0x005CBFB0 eax(s0,s1)
extern "C" Clump_t* Clump_t_FixupLoadedClumpCB_005CBFB0(Clump_t* clump, PtrList_t* list)
{
    Clump_t_InstanceAtomics_005BBCB0(clump);

    Frame_t* root = clump->rootFrame;
    const char* name = (const char*)Frame_t_GetName_005C07A0(root);
    if (name[0] == '\0' && root->child) {
        Frame_t_SetName_005C07B0(root, (const char*)Frame_t_GetName_005C07A0(root->child));
    }

    return PtrList_t_PushFront_00556F10(list, clump) ? clump : nullptr;
}

// Loads a model file ('PMLC', version 1) and adds its clumps to the list. Returns the loaded block.
// The original does not check whether the file could be read.
// @fn 0x005CC010 eax(s0,s1)
extern "C" ClumpListNode* LoadClumpFile_005CC010(const char* fileName, PtrList_t* list)
{
    ChunkHeader_t header;
    void* data = LoadFileWithHeader_0053CB60(fileName, &header, nullptr);
    ChunkHeader_t_ResolveChunk_00401140(&header, data);
    ClumpListNode* clumps = (ClumpListNode*)Sub_00401200(&header, data);
    ModelList_t_ForAllClumps_005BC510(clumps, (void*)&Clump_t_FixupLoadedClumpCB_005CBFB0, list);
    return clumps;
}

// ---- World ------------------------------------------------------------------------------------

// Loads the textures of one of the level's scenes.
// @fn 0x005CC250 void(s0)
extern "C" void World_t_LoadLevelTextures_005CC250(int32_t scene)
{
    char fileName[256];
    ResetPlatformTime();
    sprintf(fileName, "levels/%s/scene%d_pc.tex", g_LevelName_007895E4, scene);
    g_SharedTexDictionary_0078B2B0 = TextureDictionary_t_LoadWithFlush_005CC220(fileName);
}

// A method of World_t that does not use its object. Ignores a camera without a frame.
// @fn 0x005CC2C0 void(s0)
extern "C" void World_t_SetCamera_005CC2C0(Camera_t* camera)
{
    if (camera->frame) {
        g_WorldCamera_0078B218 = camera;
    }
}

// Calls callback(material, data) for every material until one call returns false.
// @fn 0x005CC5F0 void(ecx,s0,s1)
extern "C" void World_t_ForAllMaterials_005CC5F0(World_t* self, void* callback, void* data)
{
    MaterialList_t* materials = (MaterialList_t*)&self->materials;
    for (uint32_t i = 0; i < self->numMaterials; i++) {
        Material_t* material = MaterialList_t_GetMaterial_005C2E30(materials, i);
        if (!CallC<bool>(callback, material, data)) {
            break;
        }
    }
}

// Sets up which areas can be seen from each area: itself and those in its file list.
// @fn 0x005CC630 void(ecx)
extern "C" void World_t_BuildVisibilityMasks_005CC630(World_t* self)
{
    if (!FirstArea(self)) {
        return;
    }
    memset(g_VisibleAreaMasks_0078B220, 0, sizeof(g_VisibleAreaMasks_0078B220));
    for (int32_t i = 0; i < kMaxAreas; i++) {
        g_VisibleAreaMasks_0078B220[i] = AreaBit(i);
    }
    for (WorldAreaNode_t* area = FirstArea(self); area; area = area->next) {
        int32_t numVisible = area->numVisibleAreas;
        uint32_t areaId = area->areaId;
        const uint8_t* visible = area->visibleAreas;
        for (int32_t i = 0; i < numVisible; i++) {
            g_VisibleAreaMasks_0078B220[areaId] |= AreaBit(visible[i]);
        }
    }
}

// Calls callback(line, sector, data) for the sectors the line may touch.
// Returns false if a callback stopped the walk.
// @fn 0x005CCD60 al(ecx,s0,s1,s2)
extern "C" bool World_t_ForAllSectorsOnLine_005CCD60(World_t* self, void* line, void* callback, void* data)
{
    WorldAreaNode_t* area = FirstArea(self);
    if (!area) {
        return World_t_ForSectorsOnLineRecurse_005CCC30(self->rootNode, line, callback, data);
    }
    for (; area; area = area->next) {
        if (!World_t_ForSectorsOnLineRecurse_005CCC30(area->tree, line, callback, data)) {
            return false;
        }
    }
    return true;
}

// The same for the sectors a sphere may touch.
// @fn 0x005CCFD0 al(ecx,s0,s1,s2)
extern "C" bool World_t_ForAllSectorsInSphere_005CCFD0(World_t* self, void* sphere, void* callback, void* data)
{
    WorldAreaNode_t* area = FirstArea(self);
    if (!area) {
        return World_t_ForSectorsInSphereRecurse_005CCEE0(self->rootNode, sphere, callback, data);
    }
    for (; area; area = area->next) {
        if (!World_t_ForSectorsInSphereRecurse_005CCEE0(area->tree, sphere, callback, data)) {
            return false;
        }
    }
    return true;
}

// Constructor: clears the three vector arrays and leaves the rest alone.
// @fn 0x005CD100 eax(ecx)
extern "C" BspTriangleCheck_t* BspTriangleCheck_t_Constructor_005CD100(BspTriangleCheck_t* self)
{
    Vec4* const arrays[] = {self->vectors_1A4, self->vectors_7E4, self->vectors_E24};
    for (Vec4* vectors : arrays) {
        for (int32_t i = 0; i < kNumCheckTriangles; i++) {
            vectors[i].w = 0.0f;
            vectors[i].z = 0.0f;
            vectors[i].y = 0.0f;
            vectors[i].x = 0.0f;
        }
    }
    return self;
}

// Bits of the areas that have a sector at the position; 0 for a world without areas.
// The callback always stops the walk, so "stopped" means a sector was found.
// @fn 0x005CD2C0 eax(ecx,s0)
extern "C" uint32_t World_t_GetSectorMaskAt_005CD2C0(World_t* self, const Vec4* position)
{
    if (!FirstArea(self)) {
        return 0;
    }
    uint32_t mask = 0;
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, position, 0.1f);
    for (WorldAreaNode_t* area = FirstArea(self); area; area = area->next) {
        uint32_t areaId = area->areaId;
        if (!World_t_ForSectorsInSphereRecurse_005CCEE0(area->tree, &sphere, (void*)&ReturnFalse_005D13C0, nullptr)) {
            mask |= AreaBit(areaId);
        }
    }
    return mask;
}

// Rebuilds the list of visible sectors, taking each area that any visibility mask contains once.
// @fn 0x005CD360 void(ecx)
extern "C" void World_t_BuildVisibleList_005CD360(World_t* self)
{
    WorldAreaNode_t* area = FirstArea(self);
    self->visibleSectors = nullptr;
    if (!area) {
        World_t_CollectVisibleSectors_005CD190(self, self->rootNode);
        return;
    }
    uint32_t collected = 0;
    for (; area; area = area->next) {
        uint32_t bit = AreaBit(area->areaId);
        for (int32_t i = 0; i < kMaxAreas; i++) {
            if (!(collected & bit) && (g_VisibleAreaMasks_0078B220[i] & bit)) {
                collected |= bit;
                World_t_CollectVisibleSectors_005CD190(self, area->tree);
            }
        }
    }
}

// Frees the world's memory block and the level's shared textures.
// @fn 0x005CF230 eax(s0)
extern "C" int32_t World_t_Free_005CF230(World_t* world)
{
    if (world) {
        Mem_Free_00580EF0(world);
    }
    if (g_SharedTexDictionary_0078B2B0) {
        TextureDictionary_t_Destroy_005CA550(g_SharedTexDictionary_0078B2B0, 0);
        g_SharedTexDictionary_0078B2B0 = nullptr;
    }
    return 1;
}

// Adds a light to the dynamic light list unless it is there already.
// @fn 0x005CF800 void(ecx,s0)
extern "C" void World_t_AddLight_005CF800(World_t* self, Light_t* light)
{
    StdVector<Light_t*>* lights = &g_DynamicLights_0078C72C;
    g_LightsChanged_00788BE0 = 1;
    light->world = self;

    Light_t** first = lights->first;
    Light_t** last = lights->last;
    if (first) {
        uint32_t count = (uint32_t)(last - first);
        for (uint32_t i = 0; i < count; i++) {
            if (first[i] == light) {
                return;
            }
        }
        if (count < (uint32_t)(lights->end - first)) {
            *last = light;
            lights->last = last + 1;
            return;
        }
    }

    if (first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<Light_t*> inserted;
    VectorInsert4_007D0540(lights, &inserted, lights, last, &light);
}

// Empties a light list and frees its storage.
static void FreeLightList(StdVector<Light_t*>* lights)
{
    Light_t** storage = lights->first;
    lights->first = nullptr;
    lights->last = nullptr;
    lights->end = nullptr;
    if (storage) {
        Mem_Free_00580EF0(storage);
    }
}

// Releases the sectors' meshes, both light lists and the world itself.
// @fn 0x005CF8A0 void(s0)
extern "C" void World_t_Destroy_005CF8A0(World_t* world)
{
    if (world) {
        World_t_ForAllSectors_005CC4F0(world, (void*)&World_t_DestroySectorCB_005CC200, nullptr, 0);
        FreeLightList(&g_DynamicLights_0078C72C);
        FreeLightList(&g_StaticLights_0078C71C);
        World_t_Free_005CF230(world);
    }
    g_SunlightType_0078B2A0 = 0;
    g_SunlightCreated_0078B2A4 = 0;
}

// Calls callback(sector, data) for every visible sector. Returns false if a callback stopped the walk.
// @fn 0x005CF960 al(ecx,s0,s1)
extern "C" bool World_t_ForAllVisibleSectors_005CF960(World_t* self, void* callback, void* data)
{
    World_t_BuildVisibleList_005CD360(self);
    for (WorldSector_t* sector = self->visibleSectors; sector; sector = sector->nextVisible) {
        if (!CallC<bool>(callback, sector, data)) {
            return false;
        }
    }
    return true;
}

// ---- World sectors ----------------------------------------------------------------------------

// @fn 0x005CFAB0 void(ecx)
extern "C" void WorldSector_t_Instance_005CFAB0(WorldSector_t* self)
{
    if (self->meshData) {
        Mesh_t_CreateBuffers_00607310(self->meshData);
    }
}

// Draws the sector with its world's materials.
// @fn 0x005CFAC0 void(ecx,s0)
extern "C" void WorldSector_t_Render_005CFAC0(WorldSector_t* self, World_t* world)
{
    if (self->meshData) {
        Mesh_t_RenderWorldSector_00607610(self->meshData, (MaterialList_t*)&world->materials, 0);
    }
}

// @fn 0x005CFDE0 eax(ecx)
extern "C" int32_t WorldSector_t_DestroyInstance_005CFDE0(WorldSector_t* self)
{
    if (self->meshData) {
        Mesh_t_ReleaseBuffers_00607540(self->meshData);
    }
    return 1;
}

// ---- Clean-up at exit -------------------------------------------------------------------------

// FixedPool_t's destructor: frees the storage unless it belongs to someone else.
static void DestroyPool(FixedPool_t* pool)
{
    if (!pool->externalStorage) {
        Mem_Free_00580EF0(pool->storage);
    }
}

// @fn 0x00636D10 void()
extern "C" void StaticDtorAtomicPool_00636D10()
{
    DestroyPool(&g_AtomicPool_0077D680);
}

// @fn 0x00636DA0 void()
extern "C" void StaticDtorClumpPool_00636DA0()
{
    DestroyPool(&g_ClumpPool_0077E8D4);
}

// @fn 0x00636E00 void()
extern "C" void StaticDtorFramePool_00636E00()
{
    DestroyPool(&g_FramePool_00788BC4);
}

// Frees the hash buckets, last one first. Each bucket is a std::vector.
// @fn 0x00636E10 void()
extern "C" void StaticDtorMaterialAuxMap_00636E10()
{
    StdVector<uint64_t>* buckets = (StdVector<uint64_t>*)&g_MaterialAuxMap_00788C00;
    for (int32_t i = kNumMaterialAuxBuckets - 1; i >= 0; i--) {
        if (buckets[i].first) {
            Mem_Free_00580EF0(buckets[i].first);
        }
        buckets[i].first = nullptr;
        buckets[i].last = nullptr;
        buckets[i].end = nullptr;
    }
}
