// Nearest-hit and any-hit queries of lines and spheres against the world and the entities,
// and the shape tests they are built from (line, sphere, box, cylinder, plane, segment).
//
// A query that starts outside the loaded part of the world answers with
// g_UnloadedWorldResult. Distances in results are mostly squared.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/MaterialType_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float NEARLY_ZERO = 1e-5f;

enum {
    MATERIAL_IGNORED = 0x10,  // lines and spheres go through it
    CLASS_PED = 7,            // low bits of CEntity::classFlags
    ENTITY_MESH_COLLISION = 8,
    SHAPE_SPHERE = 1,
    SHAPE_TRIANGLE = 2,
    SHAPE_LINE = 6,
    SHAPE_CYLINDER = 0xB,
    HIT_KIND_ENTITY = 8,
    HIT_KIND_WORLD = 10,
};

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

// World sectors near the shape being tested, filled by the CollectWorldSectors functions.
extern "C" void* g_CollectedSectors_00705270[];
extern "C" int32_t g_CollectedSectorCount_00706370;
extern "C" int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world

// Settings of the running entity query, read by EntityPassesQueryFilter.
extern "C" uint32_t g_QueryMask_00704FE8;
extern "C" int32_t g_TestMeshEntities_0069708C;
extern "C" int32_t g_TestShapeEntities_00697090;
extern "C" int32_t g_BoundsOnly_00697088;  // test only the bounding sphere of each entity

extern "C" float g_ClosestDistance_00697084;        // line queries
extern "C" float g_ClosestCylinderDistance_00697098;  // sphere queries
extern "C" ColTriangle_t g_LineHitTriangle_0070501C;
extern "C" ColTriangle_t g_SphereHitTriangle_007050C0;
extern "C" WorldTriangle g_ClosestCylinderTriangle_007050A0;
extern "C" int32_t g_ForceSweep_0070509C;    // sweep spheres however short the movement is; only read here, never written
extern "C" float g_SweepLength_0070637C;     // set by ColSphere_t_BeginSweep
extern "C" int16_t g_MaterialTypes_0077E918[];
extern "C" uint8_t g_MaterialSeeThrough_0066A840[];  // per material type

// @abi 0x00580EF0 void(s0)
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x0060D800 void(s0,s1,s2)
extern "C" void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
extern "C" void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
extern "C" void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
extern "C" float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
extern "C" float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
extern "C" float Vec3_Length_0060DA40(const void* v);
// @abi 0x0041A300 eax(ecx)
extern "C" int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x0041A840 void(ecx)
extern "C" void Vec3Normalise_0041A840(Vec3* self);

typedef bool (*LineTriangleCallback)(ColLine_t* line, ColTriHit_t* hit, void* userData);
typedef bool (*SphereTriangleCallback)(ColSphere_t* sphere, ColTriHit_t* hit, void* userData);
// @abi 0x0060ED90 al(s0,s1,s2,s3,s4)
extern "C" bool Line_ForAllWorldTriangles_0060ED90(void* world, void* sector, ColLine_t* line, LineTriangleCallback callback, void* userData);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
extern "C" bool Sphere_ForAllWorldTriangles_0060EBE0(void* world, void* sector, ColSphere_t* sphere, SphereTriangleCallback callback, void* userData);
// Only their addresses are used here.
extern "C" bool LineWorldCb_Closest_004D4920(ColLine_t* line, ColTriHit_t* hit, int32_t* blocked);
extern "C" bool LineWorldCb_ClosestSolid_004D4970(ColLine_t* line, ColTriHit_t* hit, void* result);
extern "C" bool LineWorldCb_ClosestTri_004D5110(ColLine_t* line, ColTriHit_t* hit, ColResult_t* result);

// @abi 0x004D4B00 eax(ecx)
extern "C" int32_t ColLine_t_IsWorldLoadedHere_004D4B00(ColLine_t* self);
// @abi 0x004D52E0 void(ecx)
extern "C" void ColLine_t_CollectWorldSectors_004D52E0(ColLine_t* self);
// @abi 0x004D4E80 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitEntityClosest_004D4E80(ColLine_t* self, CEntity* entity, ColResult_t* result, float* distance);
// @abi 0x004D5040 eax(ecx,s0)
extern "C" int32_t ColLine_t_TestEntity_004D5040(ColLine_t* self, CEntity* entity);
// @abi 0x004DDE70 eax(s0)
extern "C" Vec4* ColSphere_t_BeginSweep_004DDE70(ColSphere_t* sphere);
// @abi 0x004DDAC0 void(ecx)
extern "C" void ColSphere_t_CollectWorldSectors_004DDAC0(ColSphere_t* self);
// @abi 0x004D7790 eax(s0,s1,s2)
extern "C" int32_t Sphere_FinishWorldHit_004D7790(ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x0041F086 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitTriangle_0041F086(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x004DEA10 void(ecx,s0,s1,s2,s3)
extern "C" void ColTriangle_t_Set_004DEA10(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2, const Vec4* plane);
// @abi 0x004DEB10 eax(ecx)
extern "C" void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x00414C80 void(ecx)
extern "C" void ColResult_t_Reset_00414C80(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
extern "C" ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x004A1860 eax(ecx,s0)
extern "C" void* CopyStruct28_004A1860(void* self, const void* other);
// @abi 0x004DD7B0 void()
extern "C" void ClearQueryResults_004DD7B0();
// @abi 0x005BC590 al(ecx)
extern "C" uint8_t Sub_005BC590(MaterialType_t* self);

// @abi 0x004E8720 void(ecx,s0)
extern "C" void EntityList_t_CollectAlongLine_004E8720(EntityList_t* self, ColLine_t* line);
// @abi 0x007D8970 eax(ecx)
extern "C" CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
extern "C" CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x004D47B0 eax(s0)
extern "C" int32_t EntityPassesQueryFilter_004D47B0(CEntity* entity);
// @abi 0x00427261 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(void* self);

// Defined further down.
extern "C" int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
extern "C" int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance);

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline void* SectorWorld(void* sector)
{
    return AT(void*, sector, 0x1C);
}

static inline ColSphere_t* BoundingSphere(CEntity* entity)
{
    return ((CColData*)entity->collisionObject)->instance->boundSphere;
}

// A ped that has fallen is tested around its model's position instead of its usual bounds.
static inline bool IsFallenPed(CEntity* entity)
{
    return (entity->classFlags & CLASS_PED) == CLASS_PED &&
           CPedBodyAnim_t_IsFallenOrDying_00427261(((CPed*)entity)->m_pBodyAnim);
}

static inline const Vec4& ModelPosition(CEntity* entity)
{
    return *(const Vec4*)((Clump_t*)entity->clump)->rootFrame->local.m[3];
}

// An empty list. The original leaves the first word (the vector's allocator) unset.
static inline void InitEntityList(EntityList_t& entities)
{
    entities.begin = nullptr;
    entities.end = nullptr;
    entities.capacityEnd = nullptr;
    entities.iterOwner = nullptr;
    entities.iterPos = nullptr;
}

// Common part of the two nearest-world-hit queries: runs `callback` over the triangles near
// the line, then fills the result from the triangle it kept.
static inline int32_t HitWorldClosest(ColLine_t* self, ColResult_t* result, float* distance, LineTriangleCallback callback)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    ColLine_t_CollectWorldSectors_004D52E0(self);
    g_ClosestDistance_00697084 = *distance;
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Line_ForAllWorldTriangles_0060ED90(SectorWorld(sector), sector, self, callback, result);
    }

    // The callbacks leave the triangle in the entity field.
    WorldTriangle* triangle = (WorldTriangle*)result->entity;
    if (!triangle) {
        return 0;
    }
    result->queryShapeType = SHAPE_LINE;
    result->queryShape = self;
    ColTriangle_t_Set_004DEA10(&g_LineHitTriangle_0070501C, triangle->vertices[2], triangle->vertices[1], triangle->vertices[0], &triangle->plane);
    result->hitShapeType = SHAPE_TRIANGLE;
    result->hitShape = &g_LineHitTriangle_0070501C;
    Whole(result->normal) = triangle->plane;

    // g_ClosestDistance is a fraction of the line here; the caller gets a squared distance.
    Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toHit, &self->End, &self->Start);
    Vec3_Scale_0060D860(&toHit, &toHit, g_ClosestDistance_00697084);
    Vec3_Add_0060D800(&result->point, &toHit, &self->Start);
    Vec4 fromStart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromStart, &result->point, &self->Start);
    *distance = Vec3_LengthSquared_0060DA30(&fromStart);

    result->noResponse = 1;
    result->distance = *distance;
    result->hitKind = HIT_KIND_WORLD;
    result->triangleIndex = triangle->index;
    return 1;
}

// Nearest world triangle on the line that cannot be seen through. `distance` limits the
// search (as a fraction of the line) and returns the squared distance to the hit.
// @fn 0x004D56C0 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_HitWorldClosest_004D56C0(ColLine_t* self, ColResult_t* result, float* distance)
{
    return HitWorldClosest(self, result, distance, (LineTriangleCallback)LineWorldCb_ClosestTri_004D5110);
}

// The same, but only ignored materials (and those the material filter lets through) are skipped.
// @fn 0x004D5840 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_HitWorldClosestSolid_004D5840(ColLine_t* self, ColResult_t* result, float* distance)
{
    return HitWorldClosest(self, result, distance, (LineTriangleCallback)LineWorldCb_ClosestSolid_004D4970);
}

// Nearest hit on the entities of a list. `distance` is the squared limit and is updated.
// @fn 0x004D5A40 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitEntitiesClosest_004D5A40(ColLine_t* self, EntityList_t* entities, ColResult_t* result, float* distance)
{
    int32_t found = 0;
    for (CEntity* entity = EntityList_t_First_007D8970(entities); entity; entity = EntityList_t_Next_007D8A30(entities)) {
        if (!EntityPassesQueryFilter_004D47B0(entity)) {
            continue;
        }
        if (!g_BoundsOnly_00697088) {
            if (ColLine_t_HitEntityClosest_004D4E80(self, entity, result, distance)) {
                found = 1;
            }
            continue;
        }

        ColSphere_t moved;
        ColSphere_t* sphere;
        if (IsFallenPed(entity)) {
            moved = *BoundingSphere(entity);
            Whole(moved.centre) = ModelPosition(entity);
            sphere = &moved;
        } else {
            sphere = BoundingSphere(entity);
        }
        if (Line_HitSphere_004D88E0(self, sphere, result, distance)) {
            result->queryShape = self;
            result->queryShapeType = SHAPE_LINE;
            result->hitShape = BoundingSphere(entity);
            result->hitShapeType = SHAPE_SPHERE;
            result->entity = entity;
            result->hitKind = HIT_KIND_ENTITY;
            found = 1;
            result->noResponse = (entity->flags & ENTITY_MESH_COLLISION) != 0;
            result->distance = *distance;
        }
    }
    return found;
}

// Does the line hit an entity whose material cannot be seen through?
// @fn 0x004D5E80 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_TestEntitiesSeeThrough_004D5E80(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    g_ClosestDistance_00697084 = NO_HIT_DISTANCE;
    g_TestMeshEntities_0069708C = testMeshes;
    g_QueryMask_00704FE8 = mask;
    g_TestShapeEntities_00697090 = testShapes;

    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectAlongLine_004E8720(&entities, self);
    bool hit = false;
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        // The original also checks the address of the table entry for null, which it never is.
        int16_t materialType = g_MaterialTypes_0077E918[((CTypeData*)entity->typeData)->material];
        if (g_MaterialSeeThrough_0066A840[materialType]) {
            continue;
        }
        if (EntityPassesQueryFilter_004D47B0(entity) && ColLine_t_TestEntity_004D5040(self, entity)) {
            hit = true;
            break;
        }
    }
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
    return hit;
}

// Does the line hit any entity? With `boundsOnly` only the bounding spheres are tested.
// @fn 0x004D5F80 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_TestEntities_004D5F80(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    g_ClosestDistance_00697084 = NO_HIT_DISTANCE;
    g_TestMeshEntities_0069708C = testMeshes;
    g_QueryMask_00704FE8 = mask;
    g_TestShapeEntities_00697090 = testShapes;

    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectAlongLine_004E8720(&entities, self);
    bool hit = false;
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (!EntityPassesQueryFilter_004D47B0(entity)) {
            continue;
        }
        if (!boundsOnly) {
            hit = ColLine_t_TestEntity_004D5040(self, entity) != 0;
        } else if (IsFallenPed(entity)) {
            ColSphere_t moved;
            CopyStruct28_004A1860(&moved, BoundingSphere(entity));
            Whole(moved.centre) = ModelPosition(entity);
            hit = Line_TestSphere_004D7D00(self, &moved) != 0;
        } else {
            hit = Line_TestSphere_004D7D00(self, BoundingSphere(entity)) != 0;
        }
        if (hit) {
            break;
        }
    }
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
    return hit;
}

// Common part of the two nearest-entity queries, once their settings are stored. `result` is
// only written on a hit.
static inline int32_t FindNearestEntity(ColLine_t* self, ColResult_t* result, float* distance)
{
    ColResult_t nearest;
    ColResult_t_Constructor_004DEB10(&nearest);
    nearest.queryShape = self;
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectAlongLine_004E8720(&entities, self);
    ColLine_t_HitEntitiesClosest_004D5A40(self, &entities, &nearest, &g_ClosestDistance_00697084);
    if (nearest.hitShape) {
        CopyStruct54_004945B0(result, &nearest);
    }
    *distance = g_ClosestDistance_00697084;
    int32_t hit = nearest.hitShape != nullptr;
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
    return hit;
}

// Nearest entity hit, of any kind of entity. `distance` limits the search and is updated.
// @fn 0x004D60F0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_FindEntityHit_004D60F0(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance, int32_t boundsOnly)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    g_QueryMask_00704FE8 = mask;
    g_ClosestDistance_00697084 = *distance;
    g_BoundsOnly_00697088 = boundsOnly;
    g_TestMeshEntities_0069708C = 1;
    g_TestShapeEntities_00697090 = 1;
    return FindNearestEntity(self, result, distance);
}

// As FindEntityHit, with a choice of entity kinds.
// @fn 0x004D61E0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t ColLine_t_FindEntityHitEx_004D61E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, ColResult_t* result, float* distance, int32_t boundsOnly)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    g_QueryMask_00704FE8 = mask;
    g_ClosestDistance_00697084 = *distance;
    g_TestMeshEntities_0069708C = testMeshes;
    g_TestShapeEntities_00697090 = testShapes;
    g_BoundsOnly_00697088 = boundsOnly;
    return FindNearestEntity(self, result, distance);
}

// Is there anything on the line, world or entity, that cannot be seen through?
// @fn 0x004D62E0 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes)
{
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    ClearQueryResults_004DD7B0();
    ColLine_t_CollectWorldSectors_004D52E0(self);
    g_ClosestDistance_00697084 = NO_HIT_DISTANCE;
    int32_t blocked = 0;
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Line_ForAllWorldTriangles_0060ED90(SectorWorld(sector), sector, self, (LineTriangleCallback)LineWorldCb_Closest_004D4920, &blocked);
    }
    if (blocked) {
        return 1;
    }
    return ColLine_t_TestEntitiesSeeThrough_004D5E80(self, mask, testMeshes, testShapes) != 0;
}

// Adds the squared distance from `value` to the range min..max; nothing when inside.
static inline float AddAxisDistance(float sum, float value, float min, float max)
{
    float outside;
    if (min > value) {
        outside = value - min;
    } else if (max < value) {
        outside = value - max;
    } else {
        return sum;
    }
    float squared = outside * outside;
    return squared + sum;
}

// @fn 0x004D67E0 eax(s0,s1)
extern "C" int32_t Sphere_IntersectsBox_004D67E0(const ColSphere_t* sphere, const ColBox_t* box)
{
    float distanceSq = 0.0f;
    distanceSq = AddAxisDistance(distanceSq, sphere->centre.x, box->min.x, box->max.x);
    distanceSq = AddAxisDistance(distanceSq, sphere->centre.y, box->min.y, box->max.y);
    distanceSq = AddAxisDistance(distanceSq, sphere->centre.z, box->min.z, box->max.z);
    float radiusSq = sphere->radius * sphere->radius;
    return radiusSq > distanceSq;
}

// World callback: keeps the nearest triangle the sphere touches. The triangle is copied to a
// static, and the result's entity field points to that copy.
// @fn 0x004D76B0 al(s0,s1,s2)
extern "C" bool SphereWorldCb_Closest_004D76B0(ColSphere_t* sphere, ColTriHit_t* hit, ColResult_t* result)
{
    MaterialType_t* material = (MaterialType_t*)hit->material;
    if (material && AT(int16_t, material, 0x0) == MATERIAL_IGNORED) {
        return true;
    }
    WorldTriangle* triangle = (WorldTriangle*)hit->point;
    ColTriangle_t_Set_004DEA10(&g_SphereHitTriangle_007050C0, triangle->vertices[2], triangle->vertices[1], triangle->vertices[0], &triangle->plane);
    if (!Sphere_HitTriangle_0041F086(sphere, &g_SphereHitTriangle_007050C0, result, &g_ClosestCylinderDistance_00697098)) {
        return true;
    }
    // Reads the material without the null check made above, as the original does.
    if (Sub_005BC590(material) != 1) {
        return true;
    }
    g_ClosestCylinderTriangle_007050A0 = *(const WorldTriangle*)hit->point;
    result->entity = (CEntity*)&g_ClosestCylinderTriangle_007050A0;
    result->hitKind = HIT_KIND_WORLD;
    result->triangleIndex = triangle->index;
    result->worldSector = hit->sector;
    result->worldAtomic = hit->world;
    result->distance = g_ClosestCylinderDistance_00697098;
    return true;
}

// Nearest world triangle the sphere touches. A sphere that moved further than its radius
// is swept along its movement instead.
// @fn 0x004D7BC0 eax(s0,s1,s2)
extern "C" int32_t Sphere_HitWorld_004D7BC0(ColSphere_t* sphere, ColResult_t* result, float* distance)
{
    g_ClosestCylinderDistance_00697098 = *distance;
    Whole(result->point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    result->hitShape = nullptr;
    result->distance = NO_HIT_DISTANCE;
    result->entity = nullptr;
    result->noResponse = 0;
    result->worldSector = nullptr;
    result->triangleIndex = -1;
    result->worldAtomic = nullptr;
    result->blocked = 0;
    result->queryShape = sphere;
    result->queryShapeType = SHAPE_SPHERE;
    result->hitShapeType = SHAPE_TRIANGLE;
    result->hitKind = HIT_KIND_WORLD;

    ColSphere_t_BeginSweep_004DDE70(sphere);
    if (g_ForceSweep_0070509C || sphere->radius < g_SweepLength_0070637C) {
        return Sphere_FinishWorldHit_004D7790(sphere, result, distance);
    }

    ColSphere_t_CollectWorldSectors_004DDAC0(sphere);
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Sphere_ForAllWorldTriangles_0060EBE0(SectorWorld(sector), sector, sphere, (SphereTriangleCallback)SphereWorldCb_Closest_004D76B0, result);
    }
    WorldTriangle* triangle = (WorldTriangle*)result->entity;
    if (triangle) {
        ColTriangle_t_Set_004DEA10(&g_SphereHitTriangle_007050C0, triangle->vertices[2], triangle->vertices[1], triangle->vertices[0], &triangle->plane);
        result->hitShape = &g_SphereHitTriangle_007050C0;
        // Bug in the original: stores the address of its own argument, not the sphere, so
        // this pointer is stale once the function returns.
        result->queryShape = &sphere;
        result->triangleIndex = triangle->index;
        *distance = g_ClosestCylinderDistance_00697098;
    }
    return result->hitShape != nullptr;
}

// Does the line segment touch the sphere?
// @fn 0x004D7D00 eax(s0,s1)
extern "C" int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere)
{
    Vec4 fromStart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromStart, &sphere->centre, &line->Start);
    float along = Vec3_Dot_0060D8E0(&fromStart, &line->Direction);

    // Squared distance from the centre to the infinite line.
    Vec4 projected;
    projected.x = line->Direction.x * along;
    projected.y = line->Direction.y * along;
    projected.z = line->Direction.z * along;
    projected.w = 0.0f;
    Vec4 toLine = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toLine, &projected, &fromStart);
    float distanceSq = Vec3_LengthSquared_0060DA30(&toLine);
    float radiusSq = sphere->radiusSq;
    if (distanceSq > radiusSq) {
        return 0;
    }

    // Before the start, or past the end, only a sphere around that point counts.
    if (radiusSq < Vec3_LengthSquared_0060DA30(&fromStart) && along < 0.0f) {
        return 0;
    }
    Vec4 fromEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromEnd, &sphere->centre, &line->End);
    float pastEnd = Vec3_Dot_0060D8E0(&fromEnd, &line->Direction);
    if (radiusSq < Vec3_LengthSquared_0060DA30(&fromEnd) && pastEnd > 0.0f) {
        return 0;
    }
    return 1;
}

// Sphere against sphere, if the centres are nearer than `*distance` (squared). The hit point
// is on the surface of `other`; the normal points from `other` to `sphere` and is written even
// without a hit. `*distance` becomes the squared distance from the centre of `sphere` to the point.
// @fn 0x004D85C0 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance)
{
    Vec4 between = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&between, &sphere->centre, &other->centre);
    Whole(result->normal) = between;
    float distanceSq = Vec3_LengthSquared_0060DA30(&result->normal);
    if (!(*distance > distanceSq)) {
        return 0;
    }
    float reach = other->radius + sphere->radius;
    float reachSq = reach * reach;
    if (!(reachSq > distanceSq)) {
        return 0;
    }

    if (Vec3IsZero_0041A300(&result->normal)) {
        result->normal.z = 1.0f;
    } else {
        Vec3Normalise_0041A840(&result->normal);
    }
    Vec4 toSurface = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toSurface, &result->normal, other->radius);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &other->centre, &toSurface);
    Whole(result->point) = point;

    float centreDistance = (float)sqrt(distanceSq);
    float surfaceDistance = centreDistance - other->radius;
    *distance = surfaceDistance * surfaceDistance;
    return 1;
}

// Where along the line (0 to 1) it first crosses the surface of the sphere. From a start
// inside the sphere that is the way out.
// @fn 0x004D8730 eax(s0,s1,s2)
extern "C" int32_t Line_SphereFraction_004D8730(ColLine_t* line, ColSphere_t* sphere, float* fraction)
{
    Vec4 fromCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromCentre, &line->Start, &sphere->centre);
    float a = line->LengthSquared;
    if ((float)fabs(a) < NEARLY_ZERO) {
        return 0;
    }

    // Quadratic equation; b already has its sign changed.
    float b = (float)(Vec3_Dot_0060D8E0(&line->Delta, &fromCentre) * -2.0);
    float centreDistanceSq = Vec3_Dot_0060D8E0(&fromCentre, &fromCentre);
    float radius = sphere->radius;
    float bSquared = b * b;
    float radiusSq = radius * radius;
    float discriminant = (float)(bSquared - a * 4.0 * ((double)centreDistanceSq - radiusSq));
    if (discriminant < 0.0f) {
        return 0;
    }
    float root = (float)sqrt(discriminant);
    float scale = (float)(0.5 / a);
    float exit = (float)(((double)b + root) * scale);
    float entry = (float)(((double)b - root) * scale);

    if (exit >= 0.0f && exit <= 1.0f) {
        if (entry >= 0.0f && entry <= exit) {
            *fraction = entry;
        } else {
            *fraction = exit;
        }
        return 1;
    }
    if (entry >= 0.0f && entry <= 1.0f) {
        *fraction = entry;
        return 1;
    }
    return 0;
}

// Hit point and normal of a line on a sphere, if nearer than `*distance` (squared), which is
// updated.
// @fn 0x004D88E0 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance)
{
    float fraction;
    if (!Line_SphereFraction_004D8730(line, sphere, &fraction)) {
        return 0;
    }
    Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toHit, &line->Delta, fraction);
    float distanceSq = Vec3_LengthSquared_0060DA30(&toHit);
    if (!(*distance > distanceSq)) {
        return 0;
    }
    result->distance = distanceSq;
    *distance = distanceSq;
    Vec3_Add_0060D800(&result->point, &toHit, &line->Start);
    Vec3_Sub_0060D830(&result->normal, &result->point, &sphere->centre);
    if (!Vec3IsZero_0041A300(&result->normal)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&result->normal));
        Vec3_Scale_0060D860(&result->normal, &result->normal, inverseLength);
    }
    return 1;
}

// Sphere against cylinder. The normal points from the sphere to the cylinder's centre.
// Bugs of the original: the squared distance of the centres is compared with the plain sum of
// the radii, and `distance` always becomes the sphere's radius.
// @fn 0x004D9200 eax(s0,s1,s2,s3)
extern "C" int32_t Cylinder_HitSphere_004D9200(ColSphere_t* sphere, ColCylinder_t* cylinder, ColResult_t* result, float* distance)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &cylinder->centre, &sphere->centre);
    float distanceSq = Vec3_LengthSquared_0060DA30(&direction);
    if ((double)cylinder->radius + sphere->radius < distanceSq) {
        return 0;
    }
    float alongAxis = Vec3_Dot_0060D8E0(&cylinder->axis, &direction);
    alongAxis = (float)fabs(alongAxis);
    if ((double)cylinder->height + sphere->radius < alongAxis) {
        return 0;
    }

    ColResult_t_Reset_00414C80(result);
    // The two shape types are the wrong way round in the original.
    result->queryShape = sphere;
    result->hitShape = cylinder;
    result->queryShapeType = SHAPE_CYLINDER;
    result->hitShapeType = SHAPE_SPHERE;

    bool isZero = (float)fabs(direction.x) <= NEARLY_ZERO && (float)fabs(direction.y) <= NEARLY_ZERO &&
                  (float)fabs(direction.z) <= NEARLY_ZERO;
    if (!isZero) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, inverseLength);
    }
    Vec4 toSurface = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toSurface, &direction, sphere->radius);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &sphere->centre, &toSurface);
    Whole(result->point) = point;
    Whole(result->normal) = direction;
    *distance = sphere->radius;
    return 1;
}

// Moves `point` along `direction` onto the plane of the triangle, if the point is not behind
// the plane and the movement reaches it. `distance` becomes the fraction of `direction` used;
// without a hit it holds the distance to the plane, positive when the point is behind it.
// @fn 0x004D93F0 eax(s0,s1,s2,s3)
extern "C" int32_t Ray_HitPlane_004D93F0(Vec3* point, const Vec3* direction, const ColTriangle_t* triangle, float* distance)
{
    Vec4 toPlane = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toPlane, triangle->v0, point);
    float planeDistance = Vec3_Dot_0060D8E0(&toPlane, &triangle->normal);
    *distance = planeDistance;
    if (planeDistance > 0.0f) {
        return 0;
    }
    float speed = Vec3_Dot_0060D8E0(direction, &triangle->normal);
    if (speed >= *distance) {
        return 0;
    }
    float fraction = *distance / speed;
    *distance = fraction;
    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&movement, direction, fraction);
    Vec3_Add_0060D800(point, point, &movement);
    return 1;
}

// The point of the segment from `start` to `end` nearest to `point`.
// @fn 0x004DA250 void(s0,s1,s2,s3)
extern "C" void Segment_ClosestPoint_004DA250(const Vec4* point, const Vec4* start, const Vec4* end, Vec4* closest)
{
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, end, start);
    float length = Vec3_Length_0060DA40(&direction);
    if (!(length > 0.0f)) {
        *closest = *start;
        return;
    }
    Vec3_Scale_0060D860(&direction, &direction, (float)(1.0 / length));
    Vec4 fromStart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromStart, point, start);
    float along = Vec3_Dot_0060D8E0(&direction, &fromStart);
    if (along < 0.0f) {
        *closest = *start;
        return;
    }
    if (length < along) {
        *closest = *end;
        return;
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &direction, along);
    Vec4 nearest = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&nearest, start, &offset);
    *closest = nearest;
}
