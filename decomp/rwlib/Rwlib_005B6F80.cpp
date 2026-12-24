// The render library: drawing atomics and clumps, choosing the lights that shine on an object,
// creating D3D textures, UV animation, and walking the sector tree of the BSP world.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/Atomic_t.h"
#include "mh2/classes/BspPlaneNode_t.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/Camera_t.h"
#include "mh2/classes/CharDamage_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Geometry_t.h"
#include "mh2/classes/Hierarchy_t.h"
#include "mh2/classes/Light_t.h"
#include "mh2/classes/MaterialAuxMap_t.h"
#include "mh2/classes/MaterialList_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/Mesh_t.h"
#include "mh2/classes/Shader.h"
#include "mh2/classes/ShaderManager_t.h"
#include "mh2/classes/Texture_t.h"
#include "mh2/classes/UvAnimData_t.h"
#include "mh2/classes/UvAnimator_t.h"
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

// One record of the material extension map: which extension belongs to which material.
struct MaterialAuxEntry {
    void* info;
    Material_t* material;
};

// An axis-aligned box; the fourth words are not part of it.
struct Bounds {
    float min[4];
    float max[4];
};
MH2_SIZE(Bounds, 0x20);

// A slot of the strongest-first light list.
struct SortedLight {
    Light_t* light;
    float distance;
    float intensity;
    bool isUsed;
};
MH2_SIZE(SortedLight, 0x10);

// Search for the light that is brightest at a point.
struct StrongestLightQuery {
    Vec4 point;
    Light_t* light;
    float brightness;
};
MH2_SIZE(StrongestLightQuery, 0x18);

// A .dds file as it is kept in memory until its texture is created.
struct DdsFile {
    uint32_t magic;
    uint32_t headerSize;
    uint32_t headerFlags;
    uint32_t height;
    uint32_t width;
    uint32_t pitch;
    uint32_t depth;
    uint32_t mipMapCount;
    uint8_t reserved[0x34];
    uint32_t fourCC;
    uint8_t rest[0x28];
    uint8_t pixels[1];
};
static_assert(__builtin_offsetof(DdsFile, fourCC) == 0x54, "DdsFile::fourCC");
static_assert(__builtin_offsetof(DdsFile, pixels) == 0x80, "DdsFile::pixels");

// D3DLOCKED_RECT
struct LockedRect {
    int32_t pitch;
    void* bits;
};

// A part of the world still to be looked at by World_t_CollectVisibleSectors.
struct VisibilityVisit {
    float min[3];
    int32_t frustumResult;
    float max[3];
    void* node;
};
MH2_SIZE(VisibilityVisit, 0x20);

// ---- Constants --------------------------------------------------------------------------------

enum { kAtomicVisible = 1 };
enum { kMeshSkinned = 0xE };  // all of these bits of Mesh_t::formatFlags
enum { kNumSkinMatrices = 64 };
enum { kNumMaterialAuxBuckets = 4 };
enum { kNumShaderLights = 4 };
enum { kStateLighting = 31 };

enum LightType { kLightDirectional = 0, kLightSpot = 1, kLightSpot2 = 2, kLightPoint = 3, kLightAmbient4 = 4, kLightAmbient = 5 };

enum : uint32_t { kLightAffectsObjects = 1, kLightAffectsMap = 2 };  // Light_t::flags

// CEntity::classFlags
enum : uint32_t { kClassCharacter = 3, kClassPlayer = 0x20F, kClassPedHead = 0x1000001 };

// The low byte of Texture_t::flags says what the raster is for.
enum { kRasterNormal = 1, kRasterDepthMap = 0x20, kRasterDepthStencil = 0x40 };
enum { kD3DResourceSurface = 1, kD3DResourceTexture = 3 };
enum {
    kFormatA8R8G8B8 = 0x15,
    kFormatD24X8 = 0x4D,
    kFormatD16 = 0x50,
    kFormatR16F = 0x6F,
    kFormatR32F = 0x72,
    kFormatDxt1 = 0x31545844,
    kFormatDxt5 = 0x35545844
};
enum { kDevice_CreateTexture = 0x5C, kDevice_CreateDepthStencilSurface = 0x74 };
enum { kTexture_LockRect = 0x4C, kTexture_UnlockRect = 0x50 };

// The first word of a world tree node: an axis (as a byte offset) for a plane, negative for a sector,
// and this value for the head of the area list.
enum { kNodeTypeArea = 0x29A };
enum { kLineStackSize = 32, kVisibilityStackSize = 64 };
enum { kFrustumOutside = 0, kFrustumIntersects = 2 };

// ---- Other files ------------------------------------------------------------------------------

extern "C" {
extern Matrix g_SkinMatrices_0077B680[kNumSkinMatrices];
extern Vec4 g_ZeroVector_0076CAC0;
extern Camera_t* g_Camera_00789488;
extern int32_t g_LightsChanged_00788BE0;
extern uint32_t g_GameTimeMs_006ECE6C;
extern uint32_t g_UvAnimTimeSeed_0078B214;
extern int32_t g_ShadowQuality_007604E8;  // the "shadows" setting; 2 and up use float depth maps
extern uint8_t g_0077E8D0;                // cleared after every clump that is drawn

// A static object of Clump_t_RenderLit that nothing in it uses, and its initialisation guard.
extern int32_t g_0077E8F0;
extern Vec4 g_0077E8F4;
extern Vec4 g_0077E904;
extern uint32_t g_InitGuard_0077E914;
void Sub_00636DB0();

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00618954 void()
void _invalid_parameter_noinfo_00618954();
// @abi 0x0044B4B4 eax(ecx)
int32_t vector_size_0044B4B4(const StdVector<Light_t*>* self);
// @abi 0x004ACA20 void(ecx,s0)
void VectorPushBack4_004ACA20(StdVector<Light_t*>* self, Light_t* const* value);
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
StdVectorIterator<Light_t*>* VectorEraseRange_005C2470(StdVector<Light_t*>* self, StdVectorIterator<Light_t*>* result,
    void* firstContainer, Light_t** first, void* lastContainer, Light_t** last);
// @abi 0x00539E60 eax(ecx,s0,s1:2,s3:2)
StdVectorIterator<MaterialAuxEntry>* vector_t_Erase8_00539E60(StdVector<MaterialAuxEntry>* self,
    StdVectorIterator<MaterialAuxEntry>* result, StdVectorIterator<MaterialAuxEntry> first, StdVectorIterator<MaterialAuxEntry> last);
// @abi 0x005F9970 eax(s0)
int32_t HashKey_005F9970(Material_t* const* key);

// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);
// @abi 0x0057E9F0 void(ecx,s0)
void Matrix_SetInverseOf_0057E9F0(Matrix* self, const Matrix* source);
// @abi 0x0057E730 void(ecx)
void Matrix_Transpose_0057E730(Matrix* self);
// @abi 0x0057E4D0 void(ecx,s0,s1)
void Matrix_MultiplyTransposed_0057E4D0(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057E4B0 void(ecx,s0)
void Matrix_Translate_0057E4B0(Matrix* self, const Vec4* offset);
// @abi 0x004ADEE0 eax(ecx,s0)
Matrix* Matrix_t_operatorAssign_004ADEE0(Matrix* self, const Matrix* other);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const Vec4* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec4* self);

// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
// @abi 0x005CC6E0 al(s0,s1)
bool LineIntersectsBox_005CC6E0(const void* line, const float* bounds);
// @abi 0x005CCDF0 al(s0,s1)
bool SphereIntersectsBox_005CCDF0(const void* sphere, const float* bounds);

// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);
// @abi 0x0044FB40 eax(ecx)
Matrix* GetSyncedMatrix_0044FB40(Frame_t* self);
// @abi 0x005C0BA0 eax(ecx)
Mesh_t* Geometry_t_GetMeshData_005C0BA0(Geometry_t* self);
// Shared with MemoryBufferedStream: returns the word at +8, here the geometry's skin data.
// @abi 0x0053AC60 eax(ecx)
void* MemoryBufferedStream_GetSize_0053AC60(Geometry_t* self);
// Returns its argument; here it turns a geometry into its material list.
// @abi 0x0056ABD0 eax(ecx)
MaterialList_t* ReturnThis_0056ABD0(Geometry_t* self);
// @abi 0x005C9F00 eax(ecx,s0)
const Matrix* SkinMatrices_t_GetBoneMatrix_005C9F00(void* self, int32_t bone);
// @abi 0x00607780 void(ecx,s0,s1,s2,s3,s4)
void Mesh_t_Render_00607780(Mesh_t* self, MaterialList_t* materials, int32_t numMatrices, const Matrix* matrices,
    const Matrix* matrices2, int32_t a5);
// @abi 0x005BB520 eax(s0,s1)
Atomic_t* UpdateAtomicCallback_005BB520(Atomic_t* atomic, void* data);
// @abi 0x005BBC40 eax(ecx,s0,s1)
Clump_t* Clump_t_ForAllAtomics_005BBC40(Clump_t* self, void* callback, void* data);
// @abi 0x005CC1E0 void(s0)
void UvAnimator_t_SetTimeSeed_005CC1E0(Clump_t* clump);
// @abi 0x005B8D00 eax()
CharDamage_t* CharDamage_t_GetInstance_005B8D00();
// @abi 0x005B91A0 void(ecx,s0)
void CharDamage_t_SelectEntity_005B91A0(CharDamage_t* self, CEntity* entity);

// @abi 0x005CD060 eax()
StdVector<Light_t*>* World_t_GetDynamicLightList_005CD060();
// @abi 0x005C1DF0 st0(s0,s1)
float Light_t_GetDistanceTo_005C1DF0(Light_t* light, const Vec4* point);
// @abi 0x005C15A0 void(s0,s1,s2,s3,s4)
void Light_t_InsertSorted_005C15A0(SortedLight* list, uint32_t count, Light_t* light, float intensity, float distance);
// @abi 0x005C1E50 void(s0,s1,s2,s3,s4)
void Light_t_SetShaderLight_005C1E50(const SortedLight* sorted, int32_t index, uint32_t lightMask, Vec4* ambient,
    const Vec4* point);
void Light_t_SetupLights_005C2280(StdVector<Light_t*>* lights, const Vec4* point, uint32_t lightMask, uint8_t alpha);

// @abi 0x0041D879 void(s0,s1)
void SetWorldMatrix_0041D879(const Matrix* matrix, uint32_t index);
// @abi 0x0060BFC0 eax(s0,s1)
int32_t SetRenderState_0060BFC0(int32_t state, word_t value);
// @abi 0x0060D7D0 eax()
ShaderManager_t* ShaderManager_t_GetInstance_0060D7D0();
// Shared with AISpeechRequest_t: returns the word at +C, here ShaderManager_t::shaders[1].
// @abi 0x00426330 eax(ecx)
Shader* AISpeechRequest_t_GetPriority_00426330(ShaderManager_t* self);
// @abi 0x00607C10 eax(ecx,s0)
int32_t Shader_SetLightAmbient_00607C10(Shader* self, const Vec4* colour);
// @abi 0x00607CD0 al(ecx)
bool Shader_CommitLights_00607CD0(Shader* self);

// @abi 0x005B77F0 eax(s0,s1)
int32_t Camera_t_TestSphereFrustum_005B77F0(const Vec4* centre, float radius);
// Tests a box against the view frustum: 0 outside, 1 inside, 2 partly inside.
// @abi 0x005B87B0 eax(s0)
int32_t Camera_t_TestBoxFrustum_005B87B0(const float* bounds);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// @abi 0x00404010 eax()
void* GetD3DDevice_00404010();
// @abi 0x00403142 al(s0,s1)
bool IsDeviceFormatSupported_00403142(uint32_t resourceType, uint32_t format);
// @abi 0x005CA580 eax()
uint32_t Texture_t_GetPitchAlignment_005CA580();
// @abi 0x005CA640 void(ecx,s0)
void Texture_t_SetD3DTexture_005CA640(Texture_t* self, void* d3dTexture);
// @abi 0x005CBD50 eax(s0,s1,s2)
int32_t Texture_t_GetMipSize_005CBD50(int32_t width, int32_t height, int32_t format);
}

// ---- Helpers ----------------------------------------------------------------------------------

static void UpdateFrame(Frame_t* frame)
{
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
}

// One row of a matrix: 2 is the direction it looks in, 3 its position.
static const Vec4* Row(const Matrix* matrix, int32_t row)
{
    return (const Vec4*)matrix->m[row];
}

// Characters, players and heads can show damage and blood.
static bool CanShowDamage(const CEntity* entity)
{
    uint32_t flags = entity->classFlags;
    return (flags & kClassCharacter) == kClassCharacter || (flags & kClassPlayer) == kClassPlayer ||
           (flags & kClassPedHead) == kClassPedHead;
}

// The node as a dividing plane, null if it is something else.
static BspPlaneNode_t* AsPlane(void* node)
{
    int32_t type = *(int32_t*)node;
    return type >= 0 && type < kNodeTypeArea ? (BspPlaneNode_t*)node : nullptr;
}

// The node as a sector, null if it is something else.
static WorldSector_t* AsSector(void* node)
{
    return *(int32_t*)node >= 0 ? nullptr : (WorldSector_t*)node;
}

// The first area of a world that is split into areas, otherwise null.
static WorldAreaNode_t* FirstArea(const World_t* world)
{
    auto* root = (WorldAreaNode_t*)world->rootNode;
    return root->type == kNodeTypeArea ? root : nullptr;
}

// ---- Atomics and clumps -----------------------------------------------------------------------

// Draws an atomic if it is visible. For a skinned mesh the shader's bone matrices are worked out first;
// anything else uses the matrix of its frame (or of the clump's root frame).
// @fn 0x005B6F80 void(ecx,s0:b)
extern "C" void Atomic_t_UpdateSkin_005B6F80(Atomic_t* self, bool)
{
    if (!(self->flags & kAtomicVisible)) {
        return;
    }
    Mesh_t* mesh = Geometry_t_GetMeshData_005C0BA0(self->geometry);

    if ((mesh->formatFlags & kMeshSkinned) == kMeshSkinned) {
        void* skin = MemoryBufferedStream_GetSize_0053AC60(self->geometry);
        int32_t numBones = self->hierarchy->numBones;
        SetWorldMatrix_0041D879(self->hierarchy->matrices, 0);

        Matrix rootInverse = {};
        rootInverse.m[3][3] = 1.0f;
        Matrix_SetInverseOf_0057E9F0(&rootInverse, self->hierarchy->matrices);
        Matrix_SetIdentity_0057E390(&g_SkinMatrices_0077B680[0]);

        for (int32_t i = 1; i < numBones; i++) {
            Matrix bindPose;
            Matrix_t_operatorAssign_004ADEE0(&bindPose, SkinMatrices_t_GetBoneMatrix_005C9F00(skin, i));
            Matrix_Transpose_0057E730(&bindPose);

            Matrix boneInRoot = {};
            boneInRoot.m[3][3] = 1.0f;
            Matrix_MultiplyTransposed_0057E4D0(&boneInRoot, &rootInverse, &self->hierarchy->matrices[i]);
            Matrix_MultiplyTransposed_0057E4D0(&g_SkinMatrices_0077B680[i], &bindPose, &boneInRoot);
        }

        Mesh_t_Render_00607780(mesh, ReturnThis_0056ABD0(self->geometry), numBones, g_SkinMatrices_0077B680,
            g_SkinMatrices_0077B680, 0);
        return;
    }

    Frame_t* frame = self->frame;
    if (!frame) {
        frame = self->clump->rootFrame;
        if (!frame) {
            return;
        }
    }
    UpdateFrame(frame);
    Matrix_t_operatorAssign_004ADEE0(&g_SkinMatrices_0077B680[0], &frame->world);
    Mesh_t_Render_00607780(mesh, ReturnThis_0056ABD0(self->geometry), 1, g_SkinMatrices_0077B680, g_SkinMatrices_0077B680, 0);
}

// Grows a box so that it holds the atomic's bounding sphere.
// @fn 0x005BBA60 eax(s0,s1)
extern "C" Atomic_t* Clump_t_AccumulateBoundsCB_005BBA60(Atomic_t* atomic, Bounds* bounds)
{
    Mesh_t* mesh = Geometry_t_GetMeshData_005C0BA0(atomic->geometry);
    Frame_t* frame = atomic->frame;
    UpdateFrame(frame);

    // The mesh keeps its bounding sphere at +14: centre and radius.
    Vec4 centre;
    centre.x = AT(float, mesh, 0x14);
    centre.y = AT(float, mesh, 0x18);
    centre.z = AT(float, mesh, 0x1C);
    centre.w = 0.0f;
    float radius = AT(float, mesh, 0x20);
    Vec3_TransformBy_00580410(&centre, &centre, &frame->world);

    const float low[3] = {centre.x - radius, centre.y - radius, centre.z - radius};
    const float high[3] = {centre.x + radius, centre.y + radius, centre.z + radius};
    for (int32_t i = 0; i < 3; i++) {
        bounds->min[i] = bounds->min[i] > low[i] ? low[i] : bounds->min[i];
    }
    for (int32_t i = 0; i < 3; i++) {
        bounds->max[i] = bounds->max[i] < high[i] ? high[i] : bounds->max[i];
    }
    return atomic;
}

// Draws a clump, lit by the lights around it, or unlit if lights is 0. alpha is 0 to 255.
// @fn 0x005BBD50 void(ecx,s0,s1:b,s2,s3)
extern "C" void Clump_t_RenderLit_005BBD50(Clump_t* self, int32_t alpha, uint8_t lights, int32_t, int32_t)
{
    if (!(g_InitGuard_0077E914 & 1)) {
        g_InitGuard_0077E914 |= 1;
        g_0077E904 = g_ZeroVector_0076CAC0;
        g_0077E8F0 = 0;
        g_0077E8F4 = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        atexit(Sub_00636DB0);
    }

    UvAnimator_t_SetTimeSeed_005CC1E0(self);
    if (lights) {
        Frame_t* frame = self->rootFrame;
        UpdateFrame(frame);
        // lights is only tested for 0; the lights used are always those that shine on objects.
        Light_t_SetupLights_005C2280(World_t_GetDynamicLightList_005CD060(), Row(&frame->world, 3), kLightAffectsObjects,
            (uint8_t)alpha);
    } else {
        SetRenderState_0060BFC0(kStateLighting, 0);
    }

    auto* entity = (CEntity*)self->entity;
    if (entity && CanShowDamage(entity)) {
        CharDamage_t_SelectEntity_005B91A0(CharDamage_t_GetInstance_005B8D00(), entity);
    }
    Clump_t_ForAllAtomics_005BBC40(self, (void*)&UpdateAtomicCallback_005BB520, nullptr);
    entity = (CEntity*)self->entity;
    if (entity && CanShowDamage(entity)) {
        CharDamage_t_SelectEntity_005B91A0(CharDamage_t_GetInstance_005B8D00(), nullptr);
    }
    g_0077E8D0 = 0;
}

// ---- Lights -----------------------------------------------------------------------------------

// Offers a light to a search for the brightest one at a point. Spot lights count only if the point is
// in their cone and nothing blocks the way; the brightness falls off linearly to 0 at the radius.
// @fn 0x005C0CB0 eax(s0,s1)
extern "C" Light_t* Light_t_AccumulateAtPoint_005C0CB0(Light_t* light, StrongestLightQuery* query)
{
    Frame_t* frame = light->frame;
    if (!frame) {
        return light;
    }
    if (light->type != kLightPoint && light->type != kLightSpot && light->type != kLightSpot2) {
        return light;
    }
    if (!(light->flags & (kLightAffectsObjects | kLightAffectsMap))) {
        return light;
    }

    UpdateFrame(frame);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &query->point, Row(&frame->world, 3));
    float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);
    float radius = light->radius;
    if (distanceSquared > (double)radius * radius) {
        return light;
    }

    if (light->type == kLightSpot || light->type == kLightSpot2) {
        // See Light_t_IsPointInCone for this test.
        float cosAngle = (float)cos(light->coneAngle);
        frame = light->frame;
        float cosSquared = cosAngle * cosAngle;
        UpdateFrame(frame);
        float along = Vec3_Dot_0060D8E0(&offset, Row(&frame->world, 2));
        float limit = (float)((double)along * along + 5.0);
        if (!((double)cosSquared * distanceSquared <= limit) || !(along > 0.0f)) {
            return light;
        }
        ColLine_t line;
        ColLine_t_ColLine_t_00415CF0(&line, &query->point, Row(GetSyncedMatrix_0044FB40(light->frame), 3));
        if (ColLine_t_IsSightBlocked_004D62E0(&line, 0x10400710, 1, 1)) {
            return light;
        }
    }

    float brightness = (float)(((double)light->colour[1] + light->colour[0] + light->colour[2]) / 3.0);
    float ratio = (float)((double)Vec3_Length_0060DA40(&offset) / radius);
    brightness = ratio < 1.0f ? (float)(brightness - (double)ratio * brightness) : 0.0f;
    if (query->brightness < brightness) {
        query->light = light;
        query->brightness = brightness;
    }
    return light;
}

// Whether a point is in the cone of a spot light, give or take a little. The original hands the
// angle to cos() as it is, although the default of 45 looks like degrees.
// @fn 0x005C1060 al(ecx,s0)
extern "C" bool Light_t_IsPointInCone_005C1060(Light_t* self, const Vec4* point)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, point, Row(&self->frame->local, 3));
    float distanceSquared = Vec3_LengthSquared_0060DA30(&offset);
    float cosAngle = (float)cos(self->coneAngle);
    float along = Vec3_Dot_0060D8E0(&offset, Row(&self->frame->local, 2));
    float limit = (float)((double)along * along + 5.0);
    float cosSquared = cosAngle * cosAngle;
    return (double)cosSquared * distanceSquared <= limit && along > 0.0f;
}

// How strongly a light shines on a point: its fourth colour component times (radius / 2 distance)
// squared, or that component alone for ambient lights and where distance or radius is 0.
// @fn 0x005C2180 st0(s0,s1)
extern "C" float Light_t_GetIntensityAt_005C2180(Light_t* light, const Vec4* point)
{
    bool hasFalloff = true;
    switch ((uint32_t)light->type) {
    case kLightDirectional: {
        Frame_t* frame = light->frame;
        UpdateFrame(frame);
        hasFalloff = !Vec3IsZero_0041A300(Row(&frame->world, 3));
        break;
    }
    case kLightSpot:
    case kLightSpot2:
        if (!Light_t_IsPointInCone_005C1060(light, point)) {
            return light->colour[3] * 0.0f;
        }
        break;
    case kLightAmbient4:
    case kLightAmbient:
        hasFalloff = false;
        break;
    default:
        break;
    }

    if (hasFalloff) {
        float distance = Light_t_GetDistanceTo_005C1DF0(light, point);
        float radius = light->radius;
        if (distance != 0.0f && radius != 0.0f) {
            float falloff = (float)(radius / ((double)distance + distance));
            falloff = falloff * falloff;
            return light->colour[3] * falloff;
        }
    }
    return light->colour[3] * 1.0f;
}

// Hands the shader the four lights that shine strongest on a point and the ambient colour, which comes
// from the last ambient light (type 5) in the list; Light_t_SetShaderLight adds those of type 4 to it.
// Only lights with a flag in lightMask take part.
// @fn 0x005C2280 void(s0,s1,s2,s3:b)
extern "C" void Light_t_SetupLights_005C2280(StdVector<Light_t*>* lights, const Vec4* point, uint32_t lightMask, uint8_t alpha)
{
    SortedLight sorted[kNumShaderLights];
    for (SortedLight& slot : sorted) {
        slot.light = nullptr;
        slot.distance = 3.4028234663852886e+38f;
        slot.intensity = 0.0f;
        slot.isUsed = false;
    }
    Light_t* ambientLight = nullptr;
    SetRenderState_0060BFC0(kStateLighting, 1);

    for (uint32_t i = 0; i < (uint32_t)vector_size_0044B4B4(lights); i++) {
        if (!lights->first || i >= (uint32_t)(lights->last - lights->first)) {
            _invalid_parameter_noinfo_00618954();
        }
        Light_t* light = lights->first[i];
        if (!(light->flags & lightMask)) {
            continue;
        }
        if (light->type == kLightAmbient) {
            ambientLight = light;
            continue;
        }
        float distance = Light_t_GetDistanceTo_005C1DF0(light, point);
        float intensity = Light_t_GetIntensityAt_005C2180(light, point);
        Light_t_InsertSorted_005C15A0(sorted, kNumShaderLights, light, intensity, distance);
    }

    Vec4 ambient = {0.0f, 0.0f, 0.0f, 1.0f};
    if (ambientLight) {
        ambient.x = ambientLight->colour[0];
        ambient.y = ambientLight->colour[1];
        ambient.z = ambientLight->colour[2];
    }
    ambient.w = (float)(alpha / 255.0);

    for (int32_t i = 0; i < kNumShaderLights; i++) {
        Light_t_SetShaderLight_005C1E50(&sorted[i], i, lightMask, &ambient, point);
    }
    Shader* shader = AISpeechRequest_t_GetPriority_00426330(ShaderManager_t_GetInstance_0060D7D0());
    Shader_SetLightAmbient_00607C10(shader, &ambient);
    Shader_CommitLights_00607CD0(shader);
    g_LightsChanged_00788BE0 = 2;
}

// Refills a list with the lights that can be seen: spot and point lights whose reach (16 times the
// radius, scaled by the brightness) touches the view frustum, and all lights of the other types.
// @fn 0x005C24D0 void(s0,s1)
extern "C" void Light_t_CollectVisibleLights_005C24D0(StdVector<Light_t*>* lights, StdVector<Light_t*>* visible)
{
    Light_t** last = visible->last;
    if (visible->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    Light_t** first = visible->first;
    if (first > visible->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<Light_t*> erased;
    VectorEraseRange_005C2470(visible, &erased, visible, first, visible, last);

    if (!g_Camera_00789488) {
        return;
    }
    for (uint32_t i = 0; i < (uint32_t)vector_size_0044B4B4(lights); i++) {
        if (!lights->first || i >= (uint32_t)(lights->last - lights->first)) {
            _invalid_parameter_noinfo_00618954();
        }
        Light_t* light = lights->first[i];
        if (light->type == kLightSpot || light->type == kLightSpot2 || light->type == kLightPoint) {
            Frame_t* frame = light->frame;
            float brightness = (float)(light->colour[1] * (double)0.6f + light->colour[0] * (double)0.3f +
                                       light->colour[2] * (double)0.1f);
            float radius = light->radius;
            UpdateFrame(frame);
            float reach = (float)(radius * 16.0 * brightness);
            if (!Camera_t_TestSphereFrustum_005B77F0(Row(&frame->world, 3), reach)) {
                continue;
            }
        }
        VectorPushBack4_004ACA20(visible, &light);
    }
}

// ---- Materials --------------------------------------------------------------------------------

// Removes the first extension record of a material; a bucket that becomes empty gives its memory back.
// @fn 0x005C2AD0 void(ecx,s0)
extern "C" void MaterialAuxMap_t_Erase_005C2AD0(MaterialAuxMap_t* self, Material_t* const* key)
{
    // The bucket is |hash| modulo 4.
    int32_t hash = HashKey_005F9970(key);
    uint32_t sign = (uint32_t)(hash >> 31);
    uint32_t index = (((uint32_t)hash ^ sign) - sign) & (kNumMaterialAuxBuckets - 1);
    auto* bucket = (StdVector<MaterialAuxEntry>*)self + index;

    MaterialAuxEntry* entry = bucket->first;
    if (entry > bucket->last) {
        _invalid_parameter_noinfo_00618954();
    }
    for (;;) {
        MaterialAuxEntry* last = bucket->last;
        if (bucket->first > last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry == last) {
            return;
        }
        if (entry >= bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        if (entry->material == *key) {
            break;
        }
        if (entry >= bucket->last) {
            _invalid_parameter_noinfo_00618954();
        }
        entry++;
    }

    MaterialAuxEntry* last = bucket->last;
    for (MaterialAuxEntry* next = entry + 1; next != last; next++) {
        next[-1] = *next;
    }
    bucket->last--;

    last = bucket->last;
    if (bucket->first && last - bucket->first != 0) {
        return;
    }
    if (bucket->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    MaterialAuxEntry* first = bucket->first;
    if (first > bucket->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<MaterialAuxEntry> erased;
    vector_t_Erase8_00539E60(bucket, &erased, {bucket, first}, {bucket, last});

    MaterialAuxEntry* storage = bucket->first;
    bucket->first = nullptr;
    bucket->last = nullptr;
    bucket->end = nullptr;
    if (storage) {
        Mem_Free_00580EF0(storage);
    }
}

// ---- Textures ---------------------------------------------------------------------------------

// Sets up a texture without pixels: a plain one, a depth map or a depth/stencil surface. Flag bits
// 16, 17 and 18 ask for a render target, a dynamic texture and system memory.
// @fn 0x005CA6C0 al(ecx,s0,s1,s2,s3)
extern "C" bool Texture_t_CreateRaster_005CA6C0(Texture_t* self, int32_t width, int32_t height, int32_t depth, uint32_t flags)
{
    self->height = height;
    self->width = width;
    uint32_t pitch = ((uint32_t)width * (uint32_t)depth) >> 3;
    self->depth = depth;
    uint32_t alignment = Texture_t_GetPitchAlignment_005CA580();
    self->flags = flags;
    self->pitch = (int32_t)(alignment < pitch ? pitch : alignment);
    self->mipLevels = 1;
    AT(int32_t, self, 0x68) = 0;
    self->pixels = nullptr;

    uint32_t format = kFormatA8R8G8B8;
    switch (flags & 0xFF) {
    case kRasterDepthMap:
        if (g_ShadowQuality_007604E8 > 1) {
            if (IsDeviceFormatSupported_00403142(kD3DResourceTexture, kFormatR16F)) {
                format = kFormatR16F;
            } else if (IsDeviceFormatSupported_00403142(kD3DResourceTexture, kFormatR32F)) {
                format = kFormatR32F;
            }
        }
        break;
    case kRasterDepthStencil:
        format = IsDeviceFormatSupported_00403142(kD3DResourceSurface, kFormatD24X8) ? kFormatD24X8 : kFormatD16;
        break;
    case kRasterNormal:
    default:
        break;
    }

    // Bit 16 becomes D3DUSAGE_RENDERTARGET, bit 17 D3DUSAGE_DYNAMIC, bit 18 D3DPOOL_SYSTEMMEM.
    uint32_t allFlags = self->flags;
    uint32_t usage = (((allFlags >> 8) & 0x100) | (allFlags & 0x20000)) >> 8;
    uint32_t pool = (allFlags >> 17) & 2;
    void* d3dTexture = nullptr;
    void* device = GetD3DDevice_00404010();
    if (allFlags != kRasterDepthStencil) {
        CallStd<int32_t>(VFUNC(device, kDevice_CreateTexture), device, self->width, self->height, (uint32_t)self->mipLevels,
            usage, format, pool, &d3dTexture, (void*)nullptr);
    } else {
        // No multisampling; discard is on.
        CallStd<int32_t>(VFUNC(device, kDevice_CreateDepthStencilSurface), device, self->width, self->height, format, 0, usage,
            1, &d3dTexture, (void*)nullptr);
    }
    Texture_t_SetD3DTexture_005CA640(self, d3dTexture);
    return true;
}

// Creates the D3D texture of a loaded texture from its .dds file and copies all mip levels into it.
// Formats other than DXT1 and DXT5 are taken for A8R8G8B8.
// @fn 0x005CBDA0 eax(s0)
extern "C" Texture_t* Texture_t_CreateD3DTextureCB_005CBDA0(Texture_t* texture)
{
    auto* dds = (DdsFile*)texture->pixels;
    if (!dds) {
        Texture_t_SetD3DTexture_005CA640(texture, nullptr);
        return texture;
    }

    void* d3dTexture = nullptr;
    int32_t format = kFormatA8R8G8B8;
    if (dds->fourCC == kFormatDxt1 || dds->fourCC == kFormatDxt5) {
        format = (int32_t)dds->fourCC;
    }
    dds->mipMapCount = dds->mipMapCount > 1 ? dds->mipMapCount : 1;
    uint32_t createHeight = dds->height > 4 ? dds->height : 4;
    uint32_t createWidth = dds->width > 4 ? dds->width : 4;

    void* device = GetD3DDevice_00404010();
    int32_t result = CallStd<int32_t>(VFUNC(device, kDevice_CreateTexture), device, createWidth, createHeight,
        dds->mipMapCount, 0, format, 1, &d3dTexture, (void*)nullptr);
    Texture_t_SetD3DTexture_005CA640(texture, d3dTexture);
    if (result != 0) {
        return texture;
    }

    int32_t width = (int32_t)dds->width;
    int32_t height = (int32_t)dds->height;
    const uint8_t* pixels = dds->pixels;
    for (uint32_t level = 0; level < dds->mipMapCount; level++) {
        int32_t size = Texture_t_GetMipSize_005CBD50(width, height, format);
        LockedRect locked;
        if (CallStd<int32_t>(VFUNC(d3dTexture, kTexture_LockRect), d3dTexture, level, &locked, (void*)nullptr, 0) == 0) {
            memcpy(locked.bits, pixels, (uint32_t)size);
        }
        pixels += size;
        height >>= 1;
        if (height <= 1) {
            height = 1;
        }
        width >>= 1;
        if (width <= 1) {
            width = 1;
        }
        CallStd<int32_t>(VFUNC(d3dTexture, kTexture_UnlockRect), d3dTexture, level);
    }
    return texture;
}

// Makes the texture matrix of a UV animation for the current time. With two or more frames the
// animation runs forward and back again; otherwise it scrolls without end.
// @fn 0x005CC080 void(ecx,s0)
extern "C" void UvAnimator_t_BuildMatrix_005CC080(UvAnimator_t* self, Matrix* matrix)
{
    Matrix_SetIdentity_0057E390(matrix);
    const UvAnimData_t* data = self->data;
    uint32_t msPerFrame = (uint32_t)(int64_t)(data->frameTime * 1000.0);
    if (msPerFrame == 0) {
        msPerFrame = 33;
    }
    uint32_t frame = g_GameTimeMs_006ECE6C / msPerFrame;
    if (data->useRandomOffset) {
        frame += g_UvAnimTimeSeed_0078B214;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t numFrames = data->numFrames;
    if (numFrames >= 2) {
        int32_t period = numFrames + numFrames - 2;
        int32_t step = (int32_t)frame % period;
        if (step >= numFrames) {
            step = period - step;
        }
        float steps = (float)step;
        offset.x = data->stepU * steps;
        offset.y = steps * data->stepV;
    } else {
        float steps = (float)((int32_t)frame % 1000000);
        float u = (float)fmod(data->stepU, 1.0);
        u = u * steps;
        offset.x = (float)fmod(u, 1.0);
        float v = (float)fmod(data->stepV, 1.0);
        v = v * steps;
        offset.y = (float)fmod(v, 1.0);
    }
    Matrix_Translate_0057E4B0(matrix, &offset);
}

// ---- The sector tree of the world -------------------------------------------------------------

// Calls sectorCallback(sector, data) for every sector below a plane until one returns false. A
// boxCallback(box, data), if given, can refuse a whole subtree by the box it lies in.
// @fn 0x005CC370 al(s0,s1,s2,s3,s4)
extern "C" bool World_t_ForAllSectorsRecurse_005CC370(BspPlaneNode_t* plane, void* sectorCallback, void* data,
    const Bounds* bounds, void* boxCallback)
{
    void* left = plane->left;
    void* right = plane->right;

    if (left) {
        if (AsPlane(left)) {
            Bounds leftBounds = *bounds;
            leftBounds.max[plane->axisOffset / 4] = plane->leftValue;
            if (!boxCallback || CallC<bool>(boxCallback, &leftBounds, data)) {
                if (!World_t_ForAllSectorsRecurse_005CC370(AsPlane(left), sectorCallback, data, &leftBounds, boxCallback)) {
                    return false;
                }
            }
        } else if (!CallC<bool>(sectorCallback, AsSector(left), data)) {
            return false;
        }
    }

    if (right) {
        if (AsPlane(right)) {
            Bounds rightBounds = *bounds;
            rightBounds.min[plane->axisOffset / 4] = plane->rightValue;
            if (!boxCallback || CallC<bool>(boxCallback, &rightBounds, data)) {
                if (!World_t_ForAllSectorsRecurse_005CC370(AsPlane(right), sectorCallback, data, &rightBounds, boxCallback)) {
                    return false;
                }
            }
        } else if (!CallC<bool>(sectorCallback, AsSector(right), data)) {
            return false;
        }
    }
    return true;
}

// The same for the whole world, area by area if it is split into areas.
// Without areas the result of the callback is handed on as it is.
// @fn 0x005CC4F0 al(ecx,s0,s1,s2)
extern "C" uint8_t World_t_ForAllSectors_005CC4F0(World_t* self, void* sectorCallback, void* data, void* boxCallback)
{
    auto* bounds = (const Bounds*)self->boxMin;
    if (boxCallback && !CallC<bool>(boxCallback, bounds, data)) {
        return false;
    }

    WorldAreaNode_t* area = FirstArea(self);
    if (!area) {
        void* root = self->rootNode;
        if (AsPlane(root)) {
            return World_t_ForAllSectorsRecurse_005CC370(AsPlane(root), sectorCallback, data, bounds, boxCallback);
        }
        return CallC<uint8_t>(sectorCallback, AsSector(root), data);
    }

    for (; area; area = area->next) {
        void* tree = area->tree;
        uint8_t goOn;
        if (AsPlane(tree)) {
            goOn = World_t_ForAllSectorsRecurse_005CC370(AsPlane(tree), sectorCallback, data, bounds, boxCallback);
        } else {
            goOn = CallC<uint8_t>(sectorCallback, AsSector(tree), data);
        }
        if (!goOn) {
            return false;
        }
    }
    return true;
}

// Calls callback(line, sector, data) for every sector whose box a line (two Vec4 points) touches,
// until one returns false.
// @fn 0x005CCC30 al(s0,s1,s2,s3)
extern "C" bool World_t_ForSectorsOnLineRecurse_005CCC30(void* node, const Vec4* line, void* callback, void* data)
{
    void* stack[kLineStackSize];
    void** top = stack;
    for (;;) {
        WorldSector_t* sector = AsSector(node);
        if (sector) {
            if (LineIntersectsBox_005CC6E0(line, sector->bounds) && !CallC<bool>(callback, line, sector, data)) {
                return false;
            }
        } else {
            BspPlaneNode_t* plane = AsPlane(node);
            float start = AT(float, &line[0], plane->axisOffset);
            float end = AT(float, &line[1], plane->axisOffset);
            bool touchesLeft = plane->leftValue >= start || plane->leftValue >= end;
            bool touchesRight = plane->rightValue <= start || plane->rightValue <= end;
            if (touchesLeft) {
                if (touchesRight) {
                    *top++ = plane->right;
                }
                node = plane->left;
                continue;
            }
            if (touchesRight) {
                node = plane->right;
                continue;
            }
        }
        if (top == stack) {
            return true;
        }
        node = *--top;
    }
}

// Calls callback(sphere, sector, data) for every sector whose box a sphere touches, until one
// returns false.
// @fn 0x005CCEE0 al(s0,s1,s2,s3)
extern "C" bool World_t_ForSectorsInSphereRecurse_005CCEE0(void* node, const void* sphere, void* callback, void* data)
{
    void* stack[kLineStackSize];
    void** top = stack;
    float radius = AT(float, sphere, 0x10);
    for (;;) {
        WorldSector_t* sector = AsSector(node);
        if (sector) {
            if (SphereIntersectsBox_005CCDF0(sphere, sector->bounds) && !CallC<bool>(callback, sphere, sector, data)) {
                return false;
            }
        } else {
            BspPlaneNode_t* plane = AsPlane(node);
            float centre = AT(float, sphere, plane->axisOffset);
            bool touchesLeft = plane->leftValue >= (double)centre - radius;
            bool touchesRight = plane->rightValue <= (double)centre + radius;
            if (touchesLeft) {
                if (touchesRight) {
                    *top++ = plane->right;
                }
                node = plane->left;
                continue;
            }
            if (touchesRight) {
                node = plane->right;
                continue;
            }
        }
        if (top == stack) {
            return true;
        }
        node = *--top;
    }
}

// Puts every sector below a node that is in the view frustum at the front of the world's list of
// visible sectors. Parts of the tree that are wholly inside are not tested any further.
// @fn 0x005CD190 void(ecx,s0)
extern "C" void World_t_CollectVisibleSectors_005CD190(World_t* self, void* node)
{
    NullStub_004E1150();
    VisibilityVisit stack[kVisibilityStackSize];
    memset(stack, 0, sizeof(stack));
    VisibilityVisit* top = stack;

    VisibilityVisit visit;
    for (int32_t i = 0; i < 3; i++) {
        visit.min[i] = self->boxMin[i];
        visit.max[i] = self->boxMax[i];
    }
    visit.node = node;
    visit.frustumResult = kFrustumIntersects;

    for (;;) {
        if (visit.frustumResult == kFrustumIntersects) {
            WorldSector_t* sector = AsSector(visit.node);
            visit.frustumResult = Camera_t_TestBoxFrustum_005B87B0(sector ? sector->bounds : visit.min);
        }
        if (visit.frustumResult != kFrustumOutside) {
            WorldSector_t* sector = AsSector(visit.node);
            if (!sector) {
                // Keep the left side for later and go on with the right one.
                BspPlaneNode_t* plane = AsPlane(visit.node);
                *top = visit;
                top->node = plane->left;
                AT(float, top->max, plane->axisOffset) = plane->leftValue;
                visit.node = plane->right;
                AT(float, visit.min, plane->axisOffset) = plane->rightValue;
                top++;
                continue;
            }
            sector->frustumResult = visit.frustumResult;
            sector->nextVisible = self->visibleSectors;
            self->visibleSectors = sector;
        }
        if (top == stack) {
            return;
        }
        visit = *--top;
    }
}
