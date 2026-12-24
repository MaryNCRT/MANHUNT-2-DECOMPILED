// Collision results, upright cylinders and their lists, the climbing probe of a ped, and the
// surface materials: id <-> name, texture name -> id, and the per-world table that turns a
// triangle's material index into an id.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BspTriangleCheck_t.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColCylinderList_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriQuery_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/MaterialMapper.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/Material_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/WorldSector_t.h"
#include "mh2/classes/World_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const int32_t NUM_MATERIALS = 69;
static const int32_t NUM_DEBUG_POINTS = 100;

enum {
    ENTITY_MESH_COLLISION = 8,  // CEntity::flags
    QUERY_SHAPE_CYLINDER = 0xB,
    HIT_KIND_ENTITY = 8,
    HIT_KIND_WORLD = 10,
};

// A triangle of a world sector.
struct WorldTriangle {
    uint16_t vertices[3];
    uint16_t material;  // index into the world's materials
};
MH2_SIZE(WorldTriangle, 8);

// The textures that belong to one material id, as hashes of their names.
struct MaterialTextures {
    int32_t count;
    int32_t* hashes;
};
MH2_SIZE(MaterialTextures, 8);

extern "C" ColResult_t** g_QueryResults_00705268;
extern "C" ColResult_t g_ScratchResultA_00706420;  // highest cylinder hit so far
extern "C" ColResult_t g_ScratchResultB_00706478;  // the hit just found
extern "C" float g_ProbeSphereRadius_0069C3C0;
extern "C" const char* g_MaterialNames_006D2B28[];  // MATERIAL_BAD(-1) first, then ids 0 to 68
extern "C" MaterialManager_t g_MaterialTypes_0077E918;
extern "C" uint8_t g_ReplaceMappedTextures_0077EBD0;
extern "C" void* g_ReplacementTexture_0075BF70;
extern "C" BspTriangleCheck_t g_BspTriangleCheck_0078B2B8;

extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
extern "C" void Mem_Free_00580EF0(void* memory);
extern "C" Heap_t* GetHeap_00580E30();
extern "C" void Heap_t_Free_00580D80(Heap_t* self, void* memory);
// @abi 0x00580C30 eax(ecx,s0)
extern "C" void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);
// @abi 0x004149D0 void(s0,s1,s2,s3)
extern "C" void VectorConstructorIterator_004149D0(void* array, uint32_t size, int32_t count, void* constructor);

extern "C" void Vec3_Add_0060D800(Vec3* out, const Vec3* a, const Vec3* b);
extern "C" void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);

// @abi 0x004945B0 eax(ecx,s0)
extern "C" ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
extern "C" WorldTriangle* ColResult_t_GetWorldTriangle_004DEB00(ColResult_t* self);
// @abi 0x004DEF00 eax(ecx)
extern "C" void* ColCylinder_t_Constructor_004DEF00(ColCylinder_t* self);
// @abi 0x004DAD00 eax(s0,s1)
extern "C" int32_t Cylinder_HitWorld_004DAD00(ColCylinder_t* cylinder, ColResult_t* result);
// @abi 0x004DEC50 eax(ecx,s0,s1)
extern "C" int32_t ColCylinder_t_HitMesh_004DEC50(ColCylinder_t* self, ColMesh_t* mesh, ColResult_t* result);
// @abi 0x004DD7B0 void()
extern "C" void ClearQueryResults_004DD7B0();
// @abi 0x004DE920 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_FindAllHits_004DE920(ColSphere_t* self, uint32_t mask, word_t a2);
// @abi 0x004D6620 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_FindEntityHitDefault_004D6620(ColLine_t* self, ColResult_t* result, float* distance, word_t a3);

extern "C" void CColData_CollideAllEntities_004D0F00(CColData* self);
// @abi 0x004D1FE0 eax(ecx)
extern "C" int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004F95C0 void(ecx,s0,s1)
extern "C" void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
extern "C" word_t Sub_004F93A0(CPed* self);
extern "C" void CPed_SetPedState_004F84F0(CPed* self, word_t state);
extern "C" float CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self);

extern "C" word_t ReturnZero_004E08D0();
extern "C" uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(StreamedLevelSector* levelSector, WorldSector_t* worldSector, WorldTriangle* triangle);
extern "C" uint16_t MaterialMapper_GetMaterial_005D1210(MaterialMapper* self, word_t index);
extern "C" void MaterialManager_t_InitId_005BC750(MaterialManager_t* self, uint16_t id);
extern "C" const char* MaterialManager_t_GetNameById_005BC7D0(uint16_t id);
// @abi 0x005C2660 eax(ecx)
extern "C" const char* Material_t_GetTextureName_005C2660(Material_t* self);
// @abi 0x005890A0 eax(s0)
extern "C" int32_t HashStringUpper_005890A0(const char* text);
extern "C" void MaterialMapper_Destruct_005D12F0(MaterialMapper* self);
extern "C" void MaterialMapper_CountMaterials_005D1300(MaterialMapper* self);
extern "C" uint8_t MaterialMapper_MapMaterialCB_005D12D0(word_t material, uint8_t* mapper);
// @abi 0x005CC5F0 void(ecx,s0,s1)
extern "C" void World_t_ForAllMaterials_005CC5F0(World_t* self, void* callback, void* context);
// @abi 0x005CCFD0 al(ecx,s0,s1,s2)
extern "C" bool World_t_ForAllSectorsInSphere_005CCFD0(World_t* self, ColSphere_t* sphere, void* callback, void* context);
// @abi 0x005CCD60 al(ecx,s0,s1,s2)
extern "C" bool World_t_ForAllSectorsOnLine_005CCD60(World_t* self, ColLine_t* line, void* callback, void* context);
extern "C" float SphereSector_Callback_0060EBC0(word_t a1, uint8_t* sector, uint8_t* query);
extern "C" word_t LineSector_Callback_0060ED70(word_t a1, uint8_t* sector, uint8_t* query);

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline Vec3* PositionOf(Matrix* matrix)
{
    return (Vec3*)matrix->m[3];
}

// The first field of the probe after the ped: where the probe is now.
static inline Matrix* ProbeMatrix(CObstacleProbe_t* probe)
{
    return AT(Matrix*, probe, 0x4);
}

static inline ColSphere_t* ProbeSphere(CObstacleProbe_t* probe)
{
    return AT(ColSphere_t*, probe, 0x24);
}

static inline MaterialTextures* TexturesOf(MaterialManager_t* manager)
{
    return &AT(MaterialTextures, manager, 0x8C);
}

// How far to move the sphere out of what it hit: along the normal, by the penetration and a
// little more.
// @fn 0x004DEB60 void(ecx,s0,s1)
extern "C" void ColResult_t_GetPushOutVector_004DEB60(ColResult_t* self, ColSphere_t* sphere, Vec3* out)
{
    if (self->distance < 0.0f) {
        self->distance = 0.0f;
    }
    double radius = sphere->radius;
    float distance = (float)sqrt(self->distance);  // the result holds the square
    Vec3_Scale_0060D860(out, &self->normal, (float)(radius - distance + (double)0.05f));
}

// Material id of the surface that was hit, 0 if unknown.
// @fn 0x004DEBD0 ax(ecx)
extern "C" uint16_t ColResult_t_GetMaterial_004DEBD0(ColResult_t* self)
{
    if (self->blocked != 0) {
        return 0;
    }
    if (self->hitKind == HIT_KIND_WORLD) {
        WorldSector_t* worldSector = (WorldSector_t*)self->worldSector;
        WorldTriangle* triangle = ColResult_t_GetWorldTriangle_004DEB00(self);
        return MaterialManager_t_GetTriangleMaterial_005BC720((StreamedLevelSector*)self->worldAtomic, worldSector, triangle);
    }
    if (self->hitKind == HIT_KIND_ENTITY) {
        return (uint16_t)((CTypeData*)self->entity->typeData)->material;
    }
    return 0;
}

// @fn 0x004DED20 eax(ecx,s0)
extern "C" int32_t ColCylinder_t_HitWorld_004DED20(ColCylinder_t* self, ColResult_t* result)
{
    return Cylinder_HitWorld_004DAD00(self, result);
}

// Places this cylinder where `matrix` puts `source`. The axis stays upright.
// @fn 0x004DEEA0 void(ecx,s0,s1)
extern "C" void ColCylinder_t_Transform_004DEEA0(ColCylinder_t* self, ColCylinder_t* source, Matrix* matrix)
{
    Vec3_TransformBy_00580410(&Whole(self->centre), &Whole(source->centre), matrix);
    self->radius = source->radius;
    self->height = source->height;
    Whole(self->boundCentre) = Whole(self->centre);
    float boundRadius = source->boundRadius;
    self->boundRadius = boundRadius;
    self->boundRadiusSq = boundRadius * boundRadius;
}

// Tests the cylinder against an entity that collides with its mesh.
// @fn 0x004DF050 eax(ecx,s0,s1)
extern "C" int32_t ColCylinder_t_HitEntity_004DF050(ColCylinder_t* self, CEntity* entity, ColResult_t* result)
{
    CColData* colData = (CColData*)entity->collisionObject;
    if (colData->archetype->mesh == nullptr || !(entity->flags & ENTITY_MESH_COLLISION)) {
        return 0;
    }
    ColMesh_t* mesh = colData->instance->mesh;
    if (mesh == nullptr || ColCylinder_t_HitMesh_004DEC50(self, mesh, result) == 0) {
        return 0;
    }
    result->queryShape = self;
    result->entity = entity;
    result->queryShapeType = QUERY_SHAPE_CYLINDER;
    result->hitKind = HIT_KIND_ENTITY;
    result->noResponse = (entity->flags & ENTITY_MESH_COLLISION) == ENTITY_MESH_COLLISION;
    return 1;
}

// Allocates and constructs the cylinders: new ColCylinder_t[count], whose count is kept in
// the word before the array.
// @fn 0x004DF0C0 void(ecx,s0)
extern "C" void ColCylinderList_t_Alloc_004DF0C0(ColCylinderList_t* self, uint32_t count)
{
    // A size that does not fit becomes 0xFFFFFFFF, which cannot be allocated.
    uint64_t arraySize = (uint64_t)count * sizeof(ColCylinder_t);
    uint32_t size = arraySize > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)arraySize;
    size = size > 0xFFFFFFFFu - 4 ? 0xFFFFFFFFu : size + 4;

    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(size);
    ColCylinder_t* cylinders = nullptr;
    if (block != nullptr) {
        cylinders = (ColCylinder_t*)(block + 1);
        *block = count;
        VectorConstructorIterator_004149D0(cylinders, sizeof(ColCylinder_t), (int32_t)count, (void*)&ColCylinder_t_Constructor_004DEF00);
    }
    self->cylinders = cylinders;
    self->count = count;
}

// Keeps the hit just found if it is higher than the best one so far.
// @fn 0x004DF120 void()
extern "C" void KeepHighestCylinderHit_004DF120()
{
    if (g_ScratchResultA_00706420.point.y < g_ScratchResultB_00706478.point.y) {
        CopyStruct54_004945B0(&g_ScratchResultA_00706420, &g_ScratchResultB_00706478);
    }
}

// Makes a list of as many cylinders with the same sizes; their positions are not copied.
// @fn 0x004DF240 eax(ecx)
extern "C" ColCylinderList_t* ColCylinderList_t_CloneEmpty_004DF240(ColCylinderList_t* self)
{
    ColCylinderList_t* clone = (ColCylinderList_t*)Mem_Alloc_00580ED0(sizeof(ColCylinderList_t));
    if (clone != nullptr) {
        clone->cylinders = nullptr;
        clone->count = 0;
        clone->transformed = 0;
    }
    ColCylinderList_t_Alloc_004DF0C0(clone, self->count);  // no check for a failed allocation
    for (uint32_t i = 0; i < self->count; i++) {
        clone->cylinders[i].radius = self->cylinders[i].radius;
        clone->cylinders[i].height = self->cylinders[i].height;
    }
    return clone;
}

// Moves every cylinder back to where it was before.
// @fn 0x004DF2E0 void(ecx)
extern "C" void ColCylinderList_t_RestorePrevious_004DF2E0(ColCylinderList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        ColCylinder_t* cylinder = &self->cylinders[i];
        Whole(cylinder->centre) = Whole(cylinder->prevCentre);
    }
}

// Places the cylinders where `matrix` puts those of `source`, unless that is already done.
// @fn 0x004DF320 void(ecx,s0,s1)
extern "C" void ColCylinderList_t_Transform_004DF320(ColCylinderList_t* self, ColCylinderList_t* source, Matrix* matrix)
{
    if (self->transformed != 0) {
        return;
    }
    self->matrix = matrix;
    for (uint32_t i = 0; i < self->count; i++) {
        ColCylinder_t_Transform_004DEEA0(&self->cylinders[i], &source->cylinders[i], matrix);
    }
    self->transformed = 1;
}

// Tests the first cylinder of the list against the world.
// @fn 0x004DF370 eax(ecx)
extern "C" int32_t ColCylinderList_t_HitWorld_004DF370(ColCylinderList_t* self)
{
    if (ColCylinder_t_HitWorld_004DED20(self->cylinders, &g_ScratchResultB_00706478) == 0) {
        return 0;
    }
    KeepHighestCylinderHit_004DF120();
    return 1;
}

// Tests every cylinder against an entity.
// @fn 0x004DF3A0 eax(ecx,s0)
extern "C" int32_t ColCylinderList_t_HitEntity_004DF3A0(ColCylinderList_t* self, CEntity* entity)
{
    bool hit = false;
    for (uint32_t i = 0; i < self->count; i++) {
        if (ColCylinder_t_HitEntity_004DF050(&self->cylinders[i], entity, &g_ScratchResultB_00706478) != 0) {
            KeepHighestCylinderHit_004DF120();
            hit = true;
        }
    }
    return hit;
}

// Whether the probe's sphere touches anything; keeps the first contact.
// @fn 0x005181D0 al(ecx)
extern "C" bool CObstacleProbe_t_TestCapsule_005181D0(CObstacleProbe_t* self)
{
    ClearQueryResults_004DD7B0();
    if (ColSphere_t_FindAllHits_004DE920(ProbeSphere(self), 0x8007210, 0) == 0) {
        return false;
    }
    CopyStruct54_004945B0(&AT(ColResult_t, self, 0x28), g_QueryResults_00705268[0]);
    return true;
}

// Notes how high the probe has come. True once that is more than 2.75 above its start.
// @fn 0x00518230 al(ecx)
extern "C" bool CObstacleProbe_t_RecordHeight_00518230(CObstacleProbe_t* self)
{
    Matrix* matrix = ProbeMatrix(self);
    float& maxClimb = AT(float, self, 0xD4);
    float& highestY = AT(float, self, 0xDC);

    float climb = (float)((double)PositionOf(matrix)->y - AT(float, self, 0x108) - (double)0.001f);
    float previous = maxClimb;
    maxClimb = previous < climb ? climb : previous;
    if (highestY < PositionOf(matrix)->y) {
        highestY = PositionOf(matrix)->y;
    }
    return climb > 2.75f;
}

// Adds a sphere to the ones kept for debug drawing: the centre, with the radius in the fourth
// word. The original does not check for room.
// @fn 0x00427FC6 void(ecx,s0)
extern "C" void CObstacleProbe_t_AddDebugPoint_00427FC6(CObstacleProbe_t* self, ColSphere_t* sphere)
{
    Vec4* points = (Vec4*)self->debugPoints;
    points[self->debugPointCount] = Whole(sphere->centre);
    points[self->debugPointCount].w = sphere->radius;
    self->debugPointCount++;
}

// @fn 0x00518330 void(ecx)
extern "C" void CObstacleProbe_t_ClearDebugPoints_00518330(CObstacleProbe_t* self)
{
    Vec4* points = (Vec4*)self->debugPoints;
    for (int32_t i = 0; i < NUM_DEBUG_POINTS; i++) {
        points[i] = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    }
    self->debugPointCount = 0;
}

// Puts the probe's sphere at a fixed height above the probe's matrix.
// @fn 0x00518610 void(ecx)
extern "C" void CObstacleProbe_t_UpdateSpherePos_00518610(CObstacleProbe_t* self)
{
    Vec4 offset = {0.0f, g_ProbeSphereRadius_0069C3C0, 0.0f, 0.0f};
    Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800((Vec3*)&centre, PositionOf(ProbeMatrix(self)), (Vec3*)&offset);
    Whole(ProbeSphere(self)->centre) = centre;
    Whole(ProbeSphere(self)->prevCentre) = centre;
}

// Ends a climb: the ped collides with everything again and returns to its earlier state.
// @fn 0x0051C430 void(ecx)
extern "C" void CObstacleProbe_t_FinishClimbOver_0051C430(CObstacleProbe_t* self)
{
    void* physics = self->ped->physics;
    CColData_CollideAllEntities_004D0F00((CColData*)self->ped->collisionObject);

    CPed* ped = self->ped;
    CColData_CollideAllEntities_004D0F00((CColData*)ped->collisionObject);
    AT(int32_t, ped, 0xF38) = 0;  // "collide with peds only", see CPed_SetCollisionShape

    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->ped->collisionObject);
    ped = self->ped;
    AT(uint8_t, ped, 0x2A9) = 0;
    AT(int32_t, ped, 0x2AC) = 0x3FD;
    AT(uint8_t, physics, 0x94) = 0;

    CPed_SetPedFlag_004F95C0(self->ped, 0x400, 0);
    CPed_SetPedFlag_004F95C0(self->ped, 0x800, 0);
    CPed_SetPedFlag_004F95C0(self->ped, 0x4000, 0);
    word_t earlierState = Sub_004F93A0(self->ped);
    CPed_SetPedState_004F84F0(self->ped, earlierState);
    AT(int32_t, self->ped, 0x3D4) = 0;
    ped = self->ped;
    CallThis<void>(VFUNC(ped, 0x1C4), ped);  // FinishWeaponSwitch
    CObstacleProbe_t_Reset_00519060(self);
}

// Clears the result, then looks for an entity on the line.
// @fn 0x00597D90 eax(ecx,s0,s1,s2)
extern "C" int32_t Sub_00597D90(ColLine_t* line, ColResult_t* result, float* distance, word_t a3)
{
    Whole(result->point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    result->queryShape = nullptr;
    result->distance = NO_HIT_DISTANCE;
    result->hitShape = nullptr;
    result->entity = nullptr;
    result->queryShapeType = 0;
    result->hitShapeType = 0;
    result->hitKind = 0;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->worldAtomic = nullptr;
    result->blocked = 0;
    return ColLine_t_FindEntityHitDefault_004D6620(line, result, distance, a3);
}

// Texture of the mark a shot leaves on a surface of this type, null for none.
// @fn 0x005BC5F0 eax(s0)
extern "C" const char* MaterialType_t_GetImpactTextureName_005BC5F0(int32_t type)
{
    switch (type) {
    case 2: return "FXBWOOD";
    case 3: return "FXBSTON";
    case 4: return "FXBTMET2";
    case 5: return "FXBTMET";
    case 6: return "FXBTURF";
    case 7: return "FXBPLAS";
    case 8: return "FXBPAPE";
    case 9: return "FXBMUD";
    case 10: return "FXBCERM";
    case 11: return "LBLOOD8";
    case 12: return "FXGLASS";
    default: return nullptr;
    }
}

// Frees the texture hashes. The counts stay as they were.
// @fn 0x005BC690 void(ecx)
extern "C" void MaterialManager_t_Shutdown_005BC690(MaterialManager_t* self)
{
    MaterialTextures* textures = TexturesOf(self);
    for (int32_t id = 0; id < NUM_MATERIALS; id++) {
        if (textures[id].count != 0) {
            int32_t* hashes = textures[id].hashes;
            Heap_t_Free_00580D80(GetHeap_00580E30(), hashes);
        }
        textures[id].hashes = nullptr;
    }
}

// Material id that a texture belongs to, -1 if none.
// @fn 0x005BC6D0 eax(ecx,s0)
extern "C" int32_t MaterialManager_t_FindByTextureHash_005BC6D0(MaterialManager_t* self, int32_t hash)
{
    MaterialTextures* textures = TexturesOf(self);
    for (int32_t id = 0; id < NUM_MATERIALS; id++) {
        for (int32_t i = 0; i < textures[id].count; i++) {
            if (textures[id].hashes[i] == hash) {
                return id;
            }
        }
    }
    return -1;
}

// Material id of a world triangle, from the table of the level sector it is in.
// @fn 0x005BC720 ax(s0,s1,s2)
extern "C" uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(StreamedLevelSector* levelSector, WorldSector_t* worldSector, WorldTriangle* triangle)
{
    (void)worldSector;
    uint16_t index = (uint16_t)ReturnZero_004E08D0();
    if (triangle != nullptr) {
        index += triangle->material;
    }
    MaterialMapper* mapper = &AT(MaterialMapper, levelSector, 0x28);
    return MaterialMapper_GetMaterial_005D1210(mapper, (word_t)(intptr_t)(int16_t)index);
}

// Material id of a name: -1 for MATERIAL_BAD(-1), -2 for a name that does not exist.
// @fn 0x005BC760 ax(s0)
extern "C" int16_t MaterialManager_t_FromName_005BC760(const char* name)
{
    for (int32_t i = 0; i < NUM_MATERIALS + 1; i++) {
        if (strcmp(name, g_MaterialNames_006D2B28[i]) == 0) {
            return (int16_t)(i - 1);
        }
    }
    return -2;
}

// @fn 0x005BC7E0 void(ecx)
extern "C" void MaterialManager_t_InitIds_005BC7E0(MaterialManager_t* self)
{
    for (int32_t id = 0; id < NUM_MATERIALS; id++) {
        MaterialManager_t_InitId_005BC750(self, (uint16_t)id);
    }
}

// The material's name without "MATERIAL_".
// @fn 0x005BC800 eax(ecx)
extern "C" const char* MaterialType_t_GetName_005BC800(MaterialType_t* self)
{
    return MaterialManager_t_GetNameById_005BC7D0(AT(uint16_t, self, 0)) + 9;
}

// @fn 0x005CC340 void()
extern "C" void BspTriangleCheckInitialize_005CC340()
{
    AT(int32_t, &g_BspTriangleCheck_0078B2B8, 0x0) = 1;
    AT(int32_t, &g_BspTriangleCheck_0078B2B8, 0x1A0) = 0;
    memset(&AT(uint8_t, &g_BspTriangleCheck_0078B2B8, 0x4), 0, 100 * 4);
}

// @fn 0x005D11F0 void(ecx)
extern "C" void MaterialMapper_FreeTable_005D11F0(MaterialMapper* self)
{
    int16_t* table = self->table;
    if (table != nullptr) {
        Heap_t_Free_00580D80(GetHeap_00580E30(), table);
        self->table = nullptr;
    }
}

// Fills the next table entry with the material id that the texture's name stands for.
// @fn 0x005D1220 eax(ecx,s0)
extern "C" Material_t* MaterialMapper_MapMaterial_005D1220(MaterialMapper* self, Material_t* material)
{
    const char* textureName;
    if (material->isResolved && material->texture != nullptr) {
        textureName = &AT(const char, material->texture, 0x8);
    } else {
        textureName = Material_t_GetTextureName_005C2660(material);
    }
    if (textureName == nullptr) {
        self->table[self->current] = 0;
        self->current++;
        return material;
    }

    int32_t id = MaterialManager_t_FindByTextureHash_005BC6D0(&g_MaterialTypes_0077E918, HashStringUpper_005890A0(textureName));
    if (id < 0) {
        self->numUnmapped++;
        self->table[self->current] = 0;
    } else {
        self->table[self->current] = (int16_t)id;
        if (g_ReplaceMappedTextures_0077EBD0 != 0) {
            material->texture = g_ReplacementTexture_0075BF70;
        }
    }
    self->current++;
    return material;
}

// @fn 0x005D1340 eax(ecx,s0:b)
extern "C" MaterialMapper* MaterialMapper_ScalarDeletingDtor_005D1340(MaterialMapper* self, uint8_t flags)
{
    MaterialMapper_Destruct_005D12F0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Makes the table for all materials of the world.
// @fn 0x005D1360 void(ecx)
extern "C" void MaterialMapper_Build_005D1360(MaterialMapper* self)
{
    MaterialMapper_CountMaterials_005D1300(self);
    if (self->count == 0) {
        return;
    }
    uint32_t size = (uint32_t)(self->count * 2);
    self->table = (int16_t*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), size);
    self->numUnmapped = 0;
    self->current = 0;
    World_t_ForAllMaterials_005CC5F0(self->world, (void*)&MaterialMapper_MapMaterialCB_005D12D0, self);
}

// Calls callback(sphere, hit, userData) for the world's triangles that touch the sphere, until
// it returns false.
// @fn 0x0060EBE0 al(s0,s1,s2,s3,s4)
extern "C" bool Sphere_ForAllWorldTriangles_0060EBE0(World_t* world, StreamedLevelSector* levelSector, ColSphere_t* sphere, void* callback, void* userData)
{
    ColTriQuery_t query;  // the sector callback sets query.sector
    query.callback = callback;
    query.userData = userData;
    query.world = levelSector;
    query.shape = sphere;
    World_t_ForAllSectorsInSphere_005CCFD0(world, sphere, (void*)&SphereSector_Callback_0060EBC0, &query);
    return true;
}

// The same for the triangles that the line crosses; false if the callback stopped it.
// @fn 0x0060ED90 al(s0,s1,s2,s3,s4)
extern "C" bool Line_ForAllWorldTriangles_0060ED90(World_t* world, StreamedLevelSector* levelSector, ColLine_t* line, void* callback, void* userData)
{
    ColTriQuery_t query;
    query.callback = callback;
    query.userData = userData;
    query.world = levelSector;
    query.shape = line;
    return World_t_ForAllSectorsOnLine_005CCD60(world, line, (void*)&LineSector_Callback_0060ED70, &query);
}
