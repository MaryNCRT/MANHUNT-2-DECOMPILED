// The render library's frame tree, material lists with their extension records, a few light
// helpers, texture dictionaries and textures.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/FixedPool_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MaterialAuxMap_t.h"
#include "mh2/classes/MaterialAux_MaterialDualInfo.h"
#include "mh2/classes/MaterialAux_MaterialExtensionInfo.h"
#include "mh2/classes/MaterialAux_MaterialUvAnimatorInfo.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/ModelList_t.h"
#include "mh2/classes/TextureDictionary_t.h"
#include "mh2/classes/Texture_t.h"

// One record of the material extension map: which extension belongs to which material.
struct MaterialAuxEntry {
    MaterialAux_MaterialExtensionInfo* info;
    Material_t* material;
};

// One hash bucket: a std::vector as MSVC 2005 lays it out.
struct MaterialAuxBucket {
    uint32_t unused;
    MaterialAuxEntry* begin;
    MaterialAuxEntry* end;
    MaterialAuxEntry* capacityEnd;
};
MH2_SIZE(MaterialAuxBucket, 0x10);

// A slot of the strongest-first light list built by Light_t_SetupLights.
struct SortedLight {
    Light_t* light;
    float distance;
    float intensity;
    bool isUsed;
};
MH2_SIZE(SortedLight, 0x10);

// The depth write setting a material replaced, so it can be put back after drawing.
struct SavedZWriteState {
    bool isChanged;
    uint8_t zWrite;
};

enum { kNumMaterialAuxBuckets = 4 };
enum { kExtensionDual = 0, kExtensionUvAnimator = 1 };
enum { kLightAmbient = 4 };
enum { kRenderStateZWrite = 8 };  // SetRenderState turns it into D3DRS_ZWRITEENABLE

extern "C" {
extern FixedPool_t g_FramePool_00788BC4;
extern MaterialAuxMap_t g_MaterialAuxMap_00788C00;
extern TextureDictionary_t* g_CurrentTextureDictionary_007897B0;
extern uint8_t g_007897B4;
extern ModelList_t g_ModelList_006ECE38;
extern uint8_t vt_MaterialExtensionInfo_0066AD00[];
extern uint8_t vt_MaterialDualInfo_0066AD08[];
extern uint8_t vt_MaterialUvAnimatorInfo_0066AD10[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005811B0 eax(ecx,s0)
void* FixedPool_t_Alloc_005811B0(FixedPool_t* self, int32_t size);
// @abi 0x005810C0 al(ecx,s0)
bool FixedPool_t_Free_005810C0(FixedPool_t* self, void* memory);

// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* out, const Matrix* a, const Matrix* b);
// @abi 0x004ADEE0 eax(ecx,s0)
void* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);

// @abi 0x005C0750 void(ecx)
void Frame_t_Destruct_005C0750(Frame_t* self);
// @abi 0x005C07D0 void(ecx,s0)
void Frame_t_AddChild_005C07D0(Frame_t* self, Frame_t* child);
// @abi 0x005C0820 void(ecx)
void Frame_t_MarkDirty_005C0820(Frame_t* self);
// @abi 0x00478B80 void(ecx)
void Hierarchy_t_Destruct_00478B80(Hierarchy_t* self);
// @abi 0x007D19B0 eax(ecx,s0)
Hierarchy_t* Hierarchy_t_Hierarchy_t_007D19B0(Hierarchy_t* self, const Hierarchy_t* other);
// Shared with Page: stores its argument at +8, here the frame that owns the hierarchy.
// @abi 0x00550570 void(ecx,s0)
void Page_SetManager_00550570(Hierarchy_t* self, Frame_t* owner);

// @abi 0x005C0BA0 eax(ecx)
void* Geometry_t_GetMeshData_005C0BA0(Geometry_t* self);
// @abi 0x00607540 void(ecx)
void Mesh_t_ReleaseBuffers_00607540(void* mesh);
// @abi 0x005C0CB0 eax(s0,s1)
Light_t* Light_t_AccumulateAtPoint_005C0CB0(Light_t* light, void* query);

// @abi 0x0060BFC0 void(s0,s1)
void SetRenderState_0060BFC0(int32_t state, uint32_t value);
// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// Shared with the AI goals: returns the word at +2C, here the texture's D3D object.
// @abi 0x0045EC60 eax(ecx)
void* cAI_GoalDefinition_t_GetType_0045EC60(Texture_t* self);
// @abi 0x005CA4D0 void(s0)
void TextureDictionary_t_Free_005CA4D0(TextureDictionary_t* dictionary);
// @abi 0x005CBF10 eax(s0)
Texture_t* Texture_t_DestroyRasterCB_005CBF10(Texture_t* texture);

// @abi 0x005F9970 eax(s0)
int32_t HashKey_005F9970(Material_t* const* key);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x005C2AD0 void(ecx,s0)
void MaterialAuxMap_t_Erase_005C2AD0(MaterialAuxMap_t* self, Material_t* const* key);
// @abi 0x007D21D0 void(ecx,s0)
void VectorPushBack8_007D21D0(MaterialAuxBucket* self, const MaterialAuxEntry* entry);

void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
MaterialAuxEntry* MaterialAuxMap_t_Find_005C2770(MaterialAuxMap_t* self, Material_t* const* key);
}

// The bucket a material's records are kept in: |hash| modulo 4.
static MaterialAuxBucket* BucketFor(MaterialAuxMap_t* map, Material_t* const* key)
{
    int32_t hash = HashKey_005F9970(key);
    uint32_t sign = (uint32_t)(hash >> 31);
    uint32_t index = (((uint32_t)hash ^ sign) - sign) & (kNumMaterialAuxBuckets - 1);
    return (MaterialAuxBucket*)map + index;
}

// Files a new extension record under its material.
static void AddExtension(Material_t* material, MaterialAux_MaterialExtensionInfo* info)
{
    Material_t* key = material;
    MaterialAuxBucket* bucket = BucketFor(&g_MaterialAuxMap_00788C00, &key);
    MaterialAuxEntry entry;
    entry.info = info;
    entry.material = material;
    VectorPushBack8_007D21D0(bucket, &entry);
}

// Allocates an empty dual-texture record; only some of its fields are set.
static MaterialAux_MaterialDualInfo* NewDualInfo()
{
    auto* info = (MaterialAux_MaterialDualInfo*)Mem_Alloc_00580ED0(0x14);
    if (info) {
        info->type = kExtensionDual;
        info->dualTexture = nullptr;
        info->vtable = (void**)vt_MaterialDualInfo_0066AD08;
    }
    return info;
}

// Allocates a frame from the frame pool and constructs it.
extern "C" Frame_t* Frame_t_Construct_005C0900(Frame_t* self);
static Frame_t* NewFrame()
{
    void* memory = FixedPool_t_Alloc_005811B0(&g_FramePool_00788BC4, 0xC0);
    return memory ? Frame_t_Construct_005C0900((Frame_t*)memory) : nullptr;
}

static void DeleteFrame(Frame_t* frame)
{
    if (frame) {
        Frame_t_Destruct_005C0750(frame);
        FixedPool_t_Free_005810C0(&g_FramePool_00788BC4, frame);
    }
}

// Calls callback(child, data) for each direct child until one returns false. The next child is
// read first, so the callback may destroy the one it gets.
// @fn 0x005C07F0 al(ecx,s0,s1)
extern "C" bool Frame_t_ForAllChildren_005C07F0(Frame_t* self, void* callback, void* data)
{
    Frame_t* child = self->child;
    while (child) {
        Frame_t* next = child->next;
        if (!CallC<bool>(callback, child, data)) {
            break;
        }
        child = next;
    }
    return true;
}

// Recomputes the world matrices of a frame, its later siblings and everything below them.
// @fn 0x005C0830 void(ecx,s0)
extern "C" void Frame_t_UpdateWorldMatrix_005C0830(Frame_t* self, Frame_t* parent)
{
    for (;;) {
        Matrix_Multiply_00403418(&self->world, &self->local, &parent->world);
        if (self->next) {
            Frame_t_UpdateWorldMatrix_005C0830(self->next, parent);
        }
        if (!self->child) {
            return;
        }
        parent = self;
        self = self->child;
    }
}

// Brings the world matrices of the whole tree up to date if any frame in it was moved.
// @fn 0x005C0880 void(ecx)
extern "C" void Frame_t_UpdateIfDirty_005C0880(Frame_t* self)
{
    if (!self->root->dirty) {
        return;
    }
    self->root->dirty = false;

    Frame_t* root = self->root;
    Matrix_t_operatorAssign_004ADEE0(&root->world, &root->local);
    if (root->next) {
        Frame_t_UpdateWorldMatrix_005C0830(root->next, root);
    }
    if (root->child) {
        Frame_t_UpdateWorldMatrix_005C0830(root->child, root);
    }
}

// Makes root the root of a frame and everything below it.
// @fn 0x005C08D0 al(s0,s1)
extern "C" bool Frame_t_SetRootCB_005C08D0(Frame_t* frame, Frame_t* root)
{
    frame->root = root;
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&Frame_t_SetRootCB_005C08D0, root);
    return true;
}

static void ClearMatrix(Matrix* matrix)
{
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            matrix->m[row][column] = 0.0f;
        }
    }
    matrix->m[3][3] = 1.0f;
}

// A new frame stands alone: it is its own root, with identity matrices and no name.
// @fn 0x005C0900 eax(ecx)
extern "C" Frame_t* Frame_t_Construct_005C0900(Frame_t* self)
{
    ClearMatrix(&self->local);
    ClearMatrix(&self->world);
    self->child = nullptr;
    self->next = nullptr;
    self->parent = nullptr;
    self->root = self;
    self->hierarchy = nullptr;
    self->name[0] = '\0';
    Matrix_SetIdentity_0057E390(&self->local);
    Matrix_SetIdentity_0057E390(&self->world);
    Frame_t_MarkDirty_005C0820(self);
    return self;
}

// Copies the name, local matrix and bone hierarchy of another frame, but not its links.
// @fn 0x005C09A0 eax(ecx,s0)
extern "C" Frame_t* Frame_t_CopyFrom_005C09A0(Frame_t* self, const Frame_t* other)
{
    strncpy(self->name, other->name, 31);
    Matrix_t_operatorAssign_004ADEE0(&self->local, &other->local);

    Hierarchy_t* oldHierarchy = self->hierarchy;
    if (oldHierarchy) {
        Hierarchy_t_Destruct_00478B80(oldHierarchy);
        Mem_Free_00580EF0(oldHierarchy);
    }
    self->hierarchy = nullptr;

    if (other->hierarchy) {
        auto* hierarchy = (Hierarchy_t*)Mem_Alloc_00580ED0(0x18);
        if (hierarchy) {
            hierarchy = Hierarchy_t_Hierarchy_t_007D19B0(hierarchy, other->hierarchy);
        }
        self->hierarchy = hierarchy;
        Page_SetManager_00550570(hierarchy, self);
    }
    Frame_t_MarkDirty_005C0820(self);
    return self;
}

// Destroys a frame and everything below it.
// @fn 0x005C0AA0 al(s0,s1)
extern "C" bool Frame_t_DestroyChildCB_005C0AA0(Frame_t* frame, void* /*data*/)
{
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&Frame_t_DestroyChildCB_005C0AA0, nullptr);
    DeleteFrame(frame);
    return true;
}

// Clones a frame and everything below it, and links the clone under newParent. The source's root
// pointer is left pointing at its clone, which is how the caller maps old frames to new ones; it
// has to be restored afterwards.
// @fn 0x005C0AD0 al(s0,s1)
extern "C" bool Frame_t_CloneChildCB_005C0AD0(Frame_t* source, Frame_t* newParent)
{
    Frame_t* clone = NewFrame();
    Frame_t_CopyFrom_005C09A0(clone, source);
    source->root = clone;
    Frame_t_AddChild_005C07D0(newParent, clone);
    Frame_t_ForAllChildren_005C07F0(source, (void*)&Frame_t_CloneChildCB_005C0AD0, clone);
    return true;
}

// Clones a whole frame tree and returns the new top frame. Changes the source's root pointers
// like Frame_t_CloneChildCB.
// @fn 0x005C0B20 eax(ecx)
extern "C" Frame_t* Frame_t_CloneHierarchy_005C0B20(Frame_t* self)
{
    Frame_t* clone = NewFrame();
    Frame_t_CopyFrom_005C09A0(clone, self);
    self->root = clone;
    Frame_t_ForAllChildren_005C07F0(self, (void*)&Frame_t_CloneChildCB_005C0AD0, clone);
    return clone;
}

// Destroys a whole frame tree.
// @fn 0x005C0B70 void(s0)
extern "C" void Frame_t_DestroyHierarchy_005C0B70(Frame_t* frame)
{
    Frame_t_ForAllChildren_005C07F0(frame, (void*)&Frame_t_DestroyChildCB_005C0AA0, nullptr);
    DeleteFrame(frame);
}

// The material at an index, or null when out of range.
// @fn 0x005C2E30 eax(ecx,s0)
extern "C" Material_t* MaterialList_t_GetMaterial_005C2E30(MaterialList_t* self, uint32_t index)
{
    if (index < self->count) {
        return &self->materials[index];
    }
    return nullptr;
}

// Calls callback(material, data) for every material; the callback's result is ignored.
// @fn 0x005C0BB0 eax(ecx,s0,s1)
extern "C" MaterialList_t* MaterialList_t_ForAllMaterials_005C0BB0(MaterialList_t* self, void* callback, void* data)
{
    for (uint32_t i = 0; i < self->count; i++) {
        CallC<void>(callback, MaterialList_t_GetMaterial_005C2E30(self, i), data);
    }
    return self;
}

// Drops one reference to a geometry; the last one frees its mesh buffers (not the geometry).
// @fn 0x005C0C30 eax(s0)
extern "C" int32_t Geometry_t_Release_005C0C30(Geometry_t* geometry)
{
    void* mesh = Geometry_t_GetMeshData_005C0BA0(geometry);
    if (!mesh) {
        return 0;
    }
    geometry->refCount--;
    if (geometry->refCount == 0) {
        Mesh_t_ReleaseBuffers_00607540(mesh);
    }
    return 1;
}

// Light_t_AccumulateAtPoint for a light that may not exist.
// @fn 0x005C0E90 eax(s0,s1)
extern "C" Light_t* Light_t_AccumulateAtPointSafe_005C0E90(Light_t* light, void* query)
{
    if (!light) {
        return nullptr;
    }
    return Light_t_AccumulateAtPoint_005C0CB0(light, query);
}

// Puts a light into a list kept in order of falling intensity. The weakest entry drops off the
// end; a light weaker than all of them is not added.
// @fn 0x005C15A0 void(s0,s1,s2,s3,s4)
extern "C" void Light_t_InsertSorted_005C15A0(SortedLight* list, uint32_t count, Light_t* light, float intensity, float distance)
{
    for (uint32_t i = 0; i < count; i++) {
        if (list[i].intensity < intensity) {
            for (uint32_t j = count - 1; j != i; j--) {
                list[j] = list[j - 1];
            }
            list[i].intensity = intensity;
            list[i].light = light;
            list[i].distance = distance;
            list[i].isUsed = true;
            return;
        }
    }
}

// How far a point is from the light; 0 for ambient lights (type 4 only) and lights
// without a frame.
// @fn 0x005C1DF0 st0(s0,s1)
extern "C" float Light_t_GetDistanceTo_005C1DF0(Light_t* light, const Vec3* point)
{
    Frame_t* frame = light->frame;
    if (!frame || light->type == kLightAmbient) {
        return 0.0f;
    }
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Vec3 offset;
    Vec3_Sub_0060D830(&offset, point, (const Vec3*)frame->world.m[3]);
    return Vec3_Length_0060DA40(&offset);
}

// Deletes a UV animator record; the animator itself is only freed, not destructed.
// @fn 0x005C2600 eax(ecx,s0:b)
extern "C" void* MaterialUvAnimatorInfo_Destruct_005C2600(MaterialAux_MaterialUvAnimatorInfo* self, uint8_t flags)
{
    self->vtable = (void**)vt_MaterialUvAnimatorInfo_0066AD10;
    Mem_Free_00580EF0(self->animator);
    self->vtable = (void**)vt_MaterialExtensionInfo_0066AD00;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Puts back the depth write setting that Material_t_SelectShader changed for drawing.
// @fn 0x005C2640 void(ecx,s0)
extern "C" void Material_t_RestoreZWriteState_005C2640(Material_t* /*self*/, SavedZWriteState* saved)
{
    if (saved->isChanged) {
        SetRenderState_0060BFC0(kRenderStateZWrite, saved->zWrite);
        saved->isChanged = false;
    }
}

// The name of the material's texture, whether or not the texture has been looked up yet.
// @fn 0x005C2660 eax(ecx)
extern "C" const char* Material_t_GetTextureName_005C2660(Material_t* self)
{
    if (!self->isResolved) {
        return (const char*)self->texture;
    }
    if (!self->texture) {
        return nullptr;
    }
    return ((Texture_t*)self->texture)->name;
}

// The first texture with this name (upper and lower case are the same), or null.
// @fn 0x005CA510 eax(ecx,s0)
extern "C" Texture_t* TextureDictionary_t_FindTexture_005CA510(TextureDictionary_t* self, const char* name)
{
    // The list is a ring that ends at the dictionary's own link.
    Texture_t* end = (Texture_t*)&self->head;
    for (Texture_t* texture = self->head; texture != end; texture = texture->next) {
        if (_stricmp(name, texture->name) == 0) {
            return texture;
        }
    }
    return nullptr;
}

// Looks a texture up by name in the current dictionary.
// @fn 0x005CA6A0 eax(s0)
extern "C" Texture_t* TextureDictionary_t_FindInCurrent_005CA6A0(const char* name)
{
    if (!g_CurrentTextureDictionary_007897B0) {
        return nullptr;
    }
    return TextureDictionary_t_FindTexture_005CA510(g_CurrentTextureDictionary_007897B0, name);
}

// Replaces the material's texture name with the texture itself. Keeps the name if it is in
// neither the current dictionary nor the one of the global model list.
// @fn 0x005C2680 void(ecx)
extern "C" void Material_t_ResolveTexture_005C2680(Material_t* self)
{
    if (self->isResolved) {
        return;
    }
    self->isResolved = true;
    Texture_t* texture = TextureDictionary_t_FindInCurrent_005CA6A0((const char*)self->texture);
    if (!texture && g_ModelList_006ECE38.texDictionary) {
        texture = TextureDictionary_t_FindTexture_005CA510(g_ModelList_006ECE38.texDictionary, (const char*)self->texture);
    }
    if (texture) {
        self->texture = texture;
    } else {
        self->isResolved = false;
    }
}

// @fn 0x005C26C0 eax(ecx,s0:b)
extern "C" void* MaterialExtensionInfo_Destruct_005C26C0(MaterialAux_MaterialExtensionInfo* self, uint8_t flags)
{
    self->vtable = (void**)vt_MaterialExtensionInfo_0066AD00;
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// The record of a material, or null. The _invalid_parameter_noinfo calls here and in
// MaterialAuxMap_t_First are the library's checks on vector iterators.
// @fn 0x005C2770 eax(ecx,s0)
extern "C" MaterialAuxEntry* MaterialAuxMap_t_Find_005C2770(MaterialAuxMap_t* self, Material_t* const* key)
{
    MaterialAuxBucket* bucket = BucketFor(self, key);
    MaterialAuxEntry* entry = bucket->begin;
    if (entry > bucket->end) {
        _invalid_parameter_noinfo_00618954();
    }
    MaterialAuxEntry* end = bucket->end;
    if (bucket->begin > end) {
        _invalid_parameter_noinfo_00618954();
    }
    for (; entry != end; entry++) {
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry->material == *key) {
            if (entry >= bucket->end) {
                _invalid_parameter_noinfo_00618954();
            }
            return entry;
        }
        if (entry >= bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
    }
    return nullptr;
}

// The first record of the first bucket that has any, and its material; null when the map is empty.
// @fn 0x005C2800 eax(ecx,s0)
extern "C" MaterialAuxEntry* MaterialAuxMap_t_First_005C2800(MaterialAuxMap_t* self, Material_t** outKey)
{
    MaterialAuxBucket* buckets = (MaterialAuxBucket*)self;
    for (int32_t i = 0; i < kNumMaterialAuxBuckets; i++) {
        MaterialAuxBucket* bucket = &buckets[i];
        MaterialAuxEntry* first = bucket->begin;
        if (first > bucket->end) {
            _invalid_parameter_noinfo_00618954();
        }
        MaterialAuxEntry* end = bucket->end;
        if (bucket->begin > end) {
            _invalid_parameter_noinfo_00618954();
        }
        if (first != end) {
            if (first >= bucket->end) {
                _invalid_parameter_noinfo_00618954();
            }
            *outKey = first->material;
            if (first >= bucket->end) {
                _invalid_parameter_noinfo_00618954();
            }
            return first;
        }
    }
    return nullptr;
}

// @fn 0x005C28A0 al(ecx)
extern "C" bool Material_t_HasUvAnimator_005C28A0(Material_t* self)
{
    Material_t* key = self;
    MaterialAuxEntry* entry = MaterialAuxMap_t_Find_005C2770(&g_MaterialAuxMap_00788C00, &key);
    return entry && entry->info->type == kExtensionUvAnimator;
}

// @fn 0x005C28D0 eax(ecx)
extern "C" UvAnimator_t* Material_t_GetUvAnimator_005C28D0(Material_t* self)
{
    Material_t* key = self;
    MaterialAuxEntry* entry = MaterialAuxMap_t_Find_005C2770(&g_MaterialAuxMap_00788C00, &key);
    if (entry && entry->info->type == kExtensionUvAnimator) {
        return ((MaterialAux_MaterialUvAnimatorInfo*)entry->info)->animator;
    }
    return nullptr;
}

// Deletes every extension record; used when a level is unloaded.
// @fn 0x005C2BD0 void()
extern "C" void MaterialAuxMap_t_DestroyAll_005C2BD0()
{
    Material_t* key = nullptr;
    while (MaterialAuxEntry* entry = MaterialAuxMap_t_First_005C2800(&g_MaterialAuxMap_00788C00, &key)) {
        MaterialAux_MaterialExtensionInfo* info = entry->info;
        if (info) {
            CallThis<void>(VFUNC(info, 0x0), info, 1);  // deleting destructor
        }
        MaterialAuxMap_t_Erase_005C2AD0(&g_MaterialAuxMap_00788C00, &key);
    }
}

// Sets the second texture of a material, adding a dual-texture record if it has no record yet.
// Does nothing if the material has a UV animator instead. (Like the original, crashes when out
// of memory; so do the two functions below.)
// @fn 0x005C2C30 void(ecx,s0)
extern "C" void Material_t_SetDualTexture_005C2C30(Material_t* self, void* texture)
{
    Material_t* key = self;
    MaterialAuxEntry* entry = MaterialAuxMap_t_Find_005C2770(&g_MaterialAuxMap_00788C00, &key);
    if (!entry) {
        MaterialAux_MaterialDualInfo* info = NewDualInfo();
        AddExtension(self, (MaterialAux_MaterialExtensionInfo*)info);
        info->dualTexture = texture;
    } else if (entry->info->type == kExtensionDual) {
        ((MaterialAux_MaterialDualInfo*)entry->info)->dualTexture = texture;
    }
}

// Sets the two blend settings of a material's second texture (what each one means is not known).
// @fn 0x005C2CD0 void(ecx,s0,s1)
extern "C" void Material_t_SetDualBlend_005C2CD0(Material_t* self, word_t blend0, word_t blend1)
{
    Material_t* key = self;
    MaterialAuxEntry* entry = MaterialAuxMap_t_Find_005C2770(&g_MaterialAuxMap_00788C00, &key);
    if (!entry) {
        MaterialAux_MaterialDualInfo* info = NewDualInfo();
        AddExtension(self, (MaterialAux_MaterialExtensionInfo*)info);
        AT(word_t, info, 0xC) = blend0;
        AT(word_t, info, 0x10) = blend1;
    } else if (entry->info->type == kExtensionDual) {
        AT(word_t, entry->info, 0xC) = blend0;
        AT(word_t, entry->info, 0x10) = blend1;
    }
}

// Gives a material a UV animator, adding a record if it has none yet.
// @fn 0x005C2D80 void(ecx,s0)
extern "C" void Material_t_SetUvAnimator_005C2D80(Material_t* self, UvAnimator_t* animator)
{
    Material_t* key = self;
    MaterialAuxEntry* entry = MaterialAuxMap_t_Find_005C2770(&g_MaterialAuxMap_00788C00, &key);
    if (!entry) {
        auto* info = (MaterialAux_MaterialUvAnimatorInfo*)Mem_Alloc_00580ED0(0xC);
        if (info) {
            info->type = kExtensionUvAnimator;
            info->vtable = (void**)vt_MaterialUvAnimatorInfo_0066AD10;
        }
        AddExtension(self, (MaterialAux_MaterialExtensionInfo*)info);
        info->animator = animator;
    } else if (entry->info->type == kExtensionUvAnimator) {
        ((MaterialAux_MaterialUvAnimatorInfo*)entry->info)->animator = animator;
    } else {
        // Original bug: a material that already has a dual texture makes it write through a null
        // record. volatile keeps the crash.
        AT(UvAnimator_t* volatile, nullptr, 8) = animator;
    }
}

// Looks up the textures of all materials in the list.
// @fn 0x005C2E50 void(ecx)
extern "C" void MaterialList_t_ResolveTextures_005C2E50(MaterialList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        Material_t_ResolveTexture_005C2680(MaterialList_t_GetMaterial_005C2E30(self, i));
    }
}

// @fn 0x005CA4C0 void(s0)
extern "C" void TextureDictionary_t_SetCurrent_005CA4C0(TextureDictionary_t* dictionary)
{
    g_CurrentTextureDictionary_007897B0 = dictionary;
}

// Calls callback(texture, data) for each texture until one returns 0. The next texture is read
// after the call.
// @fn 0x005CA4E0 void(ecx,s0,s1)
extern "C" void TextureDictionary_t_ForAllTextures_005CA4E0(TextureDictionary_t* self, void* callback, void* data)
{
    Texture_t* end = (Texture_t*)&self->head;
    for (Texture_t* texture = self->head; texture != end; texture = texture->next) {
        if (!CallC<word_t>(callback, texture, data)) {
            break;
        }
    }
}

// Releases the D3D textures of a dictionary and frees it. Callers pass a second argument,
// 0 where checked; the original hands it on to TextureDictionary_t_Free, which ignores it.
// @fn 0x005CA550 al(s0,s1)
extern "C" bool TextureDictionary_t_Destroy_005CA550(TextureDictionary_t* dictionary, word_t /*unused*/)
{
    if (!dictionary) {
        return false;
    }
    TextureDictionary_t_ForAllTextures_005CA4E0(dictionary, (void*)&Texture_t_DestroyRasterCB_005CBF10, nullptr);
    TextureDictionary_t_Free_005CA4D0(dictionary);
    return true;
}

// @fn 0x005CA580 eax()
extern "C" int32_t Texture_t_GetPitchAlignment_005CA580()
{
    return g_007897B4 ? 8 : 16;
}

// Sets the mask name; null clears all of it.
// @fn 0x005CA5A0 void(ecx,s0)
extern "C" void Texture_t_SetMaskName_005CA5A0(Texture_t* self, const char* name)
{
    if (!name) {
        for (int i = 0; i < 32; i++) {
            self->maskName[i] = '\0';
        }
        return;
    }
    char* out = self->maskName;
    while ((*out++ = *name++) != '\0') {
    }
}

// The render pass (1 to 3) that things with this texture are drawn in: the one set in the texture
// (the field called filter), or if that is 0, one chosen by its format flags.
// @fn 0x005CA5E0 eax(ecx)
extern "C" uint32_t Texture_t_GetRenderPass_005CA5E0(Texture_t* self)
{
    if (self->filter) {
        return self->filter;
    }
    switch (self->flags) {
        case 1:
        case 2:
        case 4:
        case 16:
            return 3;
        case 8:
            return 2;
        default:
            return 1;
    }
}

// Makes the texture's top level the render target.
// @fn 0x005CA650 al(ecx)
extern "C" bool Texture_t_SetRenderTarget_005CA650(Texture_t* self)
{
    void* surface;  // left unset if GetSurfaceLevel fails, as in the original
    void* d3dTexture = cAI_GoalDefinition_t_GetType_0045EC60(self);
    CallStd<int32_t>(VFUNC(d3dTexture, 0x48), d3dTexture, 0, &surface);  // GetSurfaceLevel
    void* device = GetD3DDevice_00404010();
    CallStd<int32_t>(VFUNC(device, 0x94), device, 0, surface);  // SetRenderTarget
    CallStd<int32_t>(VFUNC(surface, 0x8), surface);  // Release
    return true;
}

// Frees the texture's pixels, if it owns them, and releases its D3D texture. At run time the
// words at +28 and +2C, part of the mask name in the file, are flags and the D3D texture.
// @fn 0x005CA810 al(ecx)
extern "C" bool Texture_t_DestroyRaster_005CA810(Texture_t* self)
{
    if (AT(uint32_t, self, 0x28) & 5) {
        Mem_Free_00580EF0(self->pixels);
        self->pixels = nullptr;
    }
    if (cAI_GoalDefinition_t_GetType_0045EC60(self)) {
        void* d3dTexture = cAI_GoalDefinition_t_GetType_0045EC60(self);
        CallStd<int32_t>(VFUNC(d3dTexture, 0x8), d3dTexture);  // Release
        AT(void*, self, 0x2C) = nullptr;
    }
    return true;
}
