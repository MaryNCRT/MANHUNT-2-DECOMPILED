// Line queries against the world and the entities, small sphere, box and triangle tests,
// and the line and point lists of a collision archetype.
//
// The "Test" functions only say whether something is hit, the "Find" functions return the
// nearest hit, and the "HitAll" functions fill the shared list of query results.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColPointList_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/SearchSphere_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const uint32_t MAX_LINE_CONTACTS = 20;

enum {
    MATERIAL_IGNORED = 0x10,  // lines and spheres go through it
    HIT_SHAPE_TRIANGLE = 2,
    QUERY_SHAPE_CYLINDER = 0xB,
    HIT_KIND_WORLD = 10,
};

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

// Memory layout of ColPointList_t, which has no named fields yet.
struct PointList {
    Vec4* points;
    uint32_t count;
    int32_t transformed;
};
MH2_SIZE(PointList, 0xC);

// World sectors near the shape being tested, filled by the CollectWorldSectors functions.
extern "C" void* g_CollectedSectors_00705270[];
extern "C" int32_t g_CollectedSectorCount_00706370;

extern "C" uint8_t g_IsLevelStreamed_00789461;
extern "C" int32_t g_IgnoreStreaming_00704FF4;       // treat the whole world as loaded
extern "C" int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world

extern "C" ColResult_t** g_LineContacts_00705138;
extern "C" uint32_t g_LineContactCount_0070513C;
extern "C" int32_t g_QueryResultCount_0070526C;

extern "C" float g_ClosestDistance_00697084;
extern "C" float g_ClosestCylinderDistance_00697098;
extern "C" int32_t g_FilterByMaterial_00704FF0;
extern "C" WorldTriangle g_ClosestTriangle_00704FFC;
extern "C" uint8_t g_MaterialSeeThrough_0066A840[];  // per material type

extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x004149D0 void(s0,s1,s2,s3)
extern "C" void VectorConstructorIterator_004149D0(void* array, uint32_t stride, uint32_t count, void* constructor);
extern "C" void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
extern "C" float Vec3_LengthSquared_0060DA30(const void* v);
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
extern "C" void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix);
// Only its address is used here.
extern "C" void* Vec4Zero_00414A50(void* self);

// @abi 0x00586790 eax(s0)
extern "C" int32_t IsPointInLoadedSector_00586790(const Vec3* point);
typedef bool (*LineTriangleCallback)(ColLine_t* line, ColTriHit_t* hit, void* userData);
typedef bool (*SphereTriangleCallback)(ColSphere_t* sphere, ColTriHit_t* hit, void* userData);
// @abi 0x0060ED90 al(s0,s1,s2,s3,s4)
extern "C" bool Line_ForAllWorldTriangles_0060ED90(void* world, void* sector, ColLine_t* line, LineTriangleCallback callback, void* userData);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
extern "C" bool Sphere_ForAllWorldTriangles_0060EBE0(void* world, void* sector, ColSphere_t* sphere, SphereTriangleCallback callback, void* userData);
extern "C" bool LineWorldCb_TestSolid_004D48E0(ColLine_t* line, ColTriHit_t* hit, int32_t* blocked);
extern "C" bool LineWorldCb_AddResult_004D51C0(ColLine_t* line, ColTriHit_t* hit, void* userData);
extern "C" bool CylinderWorldCb_004DABB0(ColSphere_t* sphere, ColTriHit_t* hit, ColResult_t* result);

// @abi 0x00414A60 eax(ecx)
extern "C" ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
extern "C" void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
extern "C" ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
extern "C" SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004D4A30 al()
extern "C" bool AddWorldHitStub_004D4A30();
// @abi 0x004D52E0 void(ecx)
extern "C" void ColLine_t_CollectWorldSectors_004D52E0(ColLine_t* self);
// @abi 0x004DDAC0 void(ecx)
extern "C" void ColSphere_t_CollectWorldSectors_004DDAC0(ColSphere_t* self);
// @abi 0x004DED40 void(ecx)
extern "C" void ColCylinder_t_CollectWorldSectors_004DED40(ColCylinder_t* self);
// @abi 0x004D5840 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_HitWorldClosestSolid_004D5840(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D5C20 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_HitEntitiesAll_004D5C20(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly);
// @abi 0x004D5F80 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_TestEntities_004D5F80(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly);
// @abi 0x004D60F0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_FindEntityHit_004D60F0(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance, int32_t boundsOnly);
// @abi 0x004D61E0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t ColLine_t_FindEntityHitEx_004D61E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, ColResult_t* result, float* distance, int32_t boundsOnly);
// @abi 0x004D8730 eax(s0,s1,s2)
extern "C" int32_t Line_SphereFraction_004D8730(ColLine_t* line, SearchSphere_t* sphere, float* fraction);
// @abi 0x004D9B10 void(s0,s1,s2,s3)
extern "C" void Triangle_ClosestPoint_004D9B10(const ColSphere_t* sphere, const ColTriangle_t* triangle, float* distanceSq, Vec4* closest);
// @abi 0x004DA3D0 void(s0,s1,s2)
extern "C" void Triangle_ClosestPointsOnEdges_004DA3D0(const ColTriangle_t* triangle, const Vec4* point, Vec4* edgePoints);
// @abi 0x004DA420 void(s0,s1)
extern "C" void PickNearestOfThree_004DA420(const Vec4* candidates, Vec4* point);
extern "C" ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x004DD7B0 void()
extern "C" void ClearQueryResults_004DD7B0();
extern "C" void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline void ClearResult(ColResult_t* result)
{
    Whole(result->point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(result->normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    result->distance = NO_HIT_DISTANCE;
    result->queryShape = nullptr;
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
}

static inline void* SectorWorld(void* sector)
{
    return AT(void*, sector, 0x1C);
}

// Allocates what `new T[count]` does: the count in front, then the constructed elements.
// The size sticks at 0xFFFFFFFF when it overflows.
static void* NewArray(uint32_t count, uint32_t stride, void* constructor)
{
    uint64_t bytes = (uint64_t)count * stride + 4;
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes);
    if (!block) {
        return nullptr;
    }
    block[0] = count;
    VectorConstructorIterator_004149D0(block + 1, stride, count, constructor);
    return block + 1;
}

// ---- Lines against the world and the entities ----

// Is the start of the line in a part of the world that is loaded?
// @fn 0x004D4B00 eax(ecx)
extern "C" int32_t ColLine_t_IsWorldLoadedHere_004D4B00(ColLine_t* self)
{
    if (g_IgnoreStreaming_00704FF4 != 0 || !g_IsLevelStreamed_00789461) {
        return 1;
    }
    return IsPointInLoadedSector_00586790(&self->Start) != 0;
}

// World callback: keeps the nearest triangle that cannot be seen through. The triangle is
// copied to a static, and the result's entity field points to that copy.
// @fn 0x004D5110 al(s0,s1,s2)
extern "C" bool LineWorldCb_ClosestTri_004D5110(ColLine_t* line, ColTriHit_t* hit, ColResult_t* result)
{
    (void)line;
    if (!(g_ClosestDistance_00697084 > hit->distance)) {
        return true;
    }
    const int16_t* material = (const int16_t*)hit->material;
    if (material && (*material == MATERIAL_IGNORED || g_MaterialSeeThrough_0066A840[*material])) {
        return true;
    }
    g_ClosestTriangle_00704FFC = *(const WorldTriangle*)hit->point;
    result->entity = (CEntity*)&g_ClosestTriangle_00704FFC;
    result->worldSector = hit->sector;
    result->worldAtomic = hit->world;
    g_ClosestDistance_00697084 = hit->distance;
    return true;
}

// Does the line hit anything solid in the world?
// @fn 0x004D5630 eax(ecx)
extern "C" int32_t ColLine_t_TestWorld_004D5630(ColLine_t* self)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    ColLine_t_CollectWorldSectors_004D52E0(self);
    g_ClosestDistance_00697084 = NO_HIT_DISTANCE;
    int32_t blocked = 0;
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Line_ForAllWorldTriangles_0060ED90(SectorWorld(sector), sector, self, (LineTriangleCallback)LineWorldCb_TestSolid_004D48E0, &blocked);
    }
    return blocked;
}

// Adds every world hit to the query results. Returns whether the list has any result,
// earlier ones included.
// @fn 0x004D59C0 eax(ecx)
extern "C" int32_t ColLine_t_HitWorldAll_004D59C0(ColLine_t* self)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        if (g_UnloadedWorldResult_00704FF8 != 0) {
            AddWorldHitStub_004D4A30();
        }
        return g_UnloadedWorldResult_00704FF8;
    }
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    ColLine_t_CollectWorldSectors_004D52E0(self);
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Line_ForAllWorldTriangles_0060ED90(SectorWorld(sector), sector, self, LineWorldCb_AddResult_004D51C0, self);
    }
    return g_QueryResultCount_0070526C != 0;
}

// Nearest solid world hit, into a cleared result.
// @fn 0x004D5BC0 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance)
{
    ClearResult(result);
    return ColLine_t_HitWorldClosestSolid_004D5840(self, result, distance);
}

// Does the line hit the world or an entity?
// @fn 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
extern "C" int32_t ColLine_t_TestAll_004D63A0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly, uint8_t filterByMaterial)
{
    if (self->LengthSquared == 0.0f) {
        return 0;
    }
    g_FilterByMaterial_00704FF0 = filterByMaterial;
    int32_t hit = 1;
    if (!ColLine_t_TestWorld_004D5630(self)) {
        hit = ColLine_t_TestEntities_004D5F80(self, mask, testMeshes, testShapes, boundsOnly) != 0;
    }
    g_FilterByMaterial_00704FF0 = 0;
    return hit;
}

// Nearest hit on the world or an entity. `distance` limits the search and is updated.
// @fn 0x004D6410 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance)
{
    ClearResult(result);
    ColLine_t_HitWorldClosestSolid_004D5840(self, result, distance);
    ColLine_t_FindEntityHit_004D60F0(self, mask, result, distance, 0);
    return result->hitShape != nullptr;
}

// As FindClosestHit, with a choice of entity kinds and the material filter.
// @fn 0x004D6490 eax(ecx,s0,s1,s2,s3,s4,s5,s6:b)
extern "C" int32_t ColLine_t_FindClosestHitEx_004D6490(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, ColResult_t* result, float* distance, int32_t boundsOnly, uint8_t filterByMaterial)
{
    ClearResult(result);
    g_FilterByMaterial_00704FF0 = filterByMaterial;
    ColLine_t_HitWorldClosestSolid_004D5840(self, result, distance);
    ColLine_t_FindEntityHitEx_004D61E0(self, mask, testMeshes, testShapes, result, distance, boundsOnly);
    g_FilterByMaterial_00704FF0 = 0;
    return result->hitShape != nullptr;
}

// Fills the query results with every hit on the world and the entities.
// @fn 0x00434A8C eax(ecx,s0,s1,s2,s3,s4:b)
extern "C" int32_t ColLine_t_HitAll_00434A8C(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly, uint8_t filterByMaterial)
{
    g_FilterByMaterial_00704FF0 = filterByMaterial;
    ClearQueryResults_004DD7B0();
    ColLine_t_HitWorldAll_004D59C0(self);
    ColLine_t_HitEntitiesAll_004D5C20(self, mask, testMeshes, testShapes, boundsOnly);
    int32_t hit = g_QueryResultCount_0070526C != 0;
    g_FilterByMaterial_00704FF0 = 0;
    return hit;
}

// @fn 0x004D6580 eax(ecx,s0)
extern "C" int32_t ColLine_t_TestEntitiesDefault_004D6580(ColLine_t* self, int32_t boundsOnly)
{
    return ColLine_t_TestEntities_004D5F80(self, 0, 1, 1, boundsOnly);
}

// @fn 0x004D65A0 eax(ecx,s0)
extern "C" int32_t ColLine_t_HitEntitiesAllDefault_004D65A0(ColLine_t* self, int32_t boundsOnly)
{
    return ColLine_t_HitEntitiesAll_004D5C20(self, 0, 1, 1, boundsOnly);
}

// Nearest entity hit, into a cleared result.
// @fn 0x004D65C0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t ColLine_t_FindEntityHitExClear_004D65C0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, ColResult_t* result, float* distance, int32_t boundsOnly)
{
    ClearResult(result);
    return ColLine_t_FindEntityHitEx_004D61E0(self, mask, testMeshes, testShapes, result, distance, boundsOnly);
}

// @fn 0x004D6620 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_FindEntityHitDefault_004D6620(ColLine_t* self, ColResult_t* result, float* distance, int32_t boundsOnly)
{
    if (!ColLine_t_IsWorldLoadedHere_004D4B00(self)) {
        return g_UnloadedWorldResult_00704FF8;
    }
    return ColLine_t_FindEntityHit_004D60F0(self, 0, result, distance, boundsOnly);
}

// Does the line hit the world or any entity at all?
// @fn 0x004D6660 eax(ecx)
extern "C" int32_t ColLine_t_TestAnything_004D6660(ColLine_t* self)
{
    if (ColLine_t_TestWorld_004D5630(self)) {
        return 1;
    }
    return ColLine_t_TestEntitiesDefault_004D6580(self, 0);
}

// FindClosestHit without an entity mask.
// @fn 0x004D6680 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_FindClosestHitDefault_004D6680(ColLine_t* self, ColResult_t* result, float* distance)
{
    ClearResult(result);
    ColLine_t_HitWorldClosestSolid_004D5840(self, result, distance);
    ColLine_t_FindEntityHitDefault_004D6620(self, result, distance, 0);
    return result->hitShape != nullptr;
}

// HitAll without an entity mask. The material filter stays as it is.
// @fn 0x004D6700 eax(ecx)
extern "C" int32_t ColLine_t_HitAllDefault_004D6700(ColLine_t* self)
{
    ClearQueryResults_004DD7B0();
    ColLine_t_HitWorldAll_004D59C0(self);
    ColLine_t_HitEntitiesAllDefault_004D65A0(self, 0);
    return g_QueryResultCount_0070526C != 0;
}

// ---- Spheres, boxes, triangles and cylinders ----

// World callback: stops at the first triangle that is not of the ignored material.
// @fn 0x004D6750 al(s0,s1,s2)
extern "C" bool SphereWorldCb_Test_004D6750(ColSphere_t* sphere, ColTriHit_t* hit, int32_t* touched)
{
    (void)sphere;
    const int16_t* material = (const int16_t*)hit->material;
    if (material && *material == MATERIAL_IGNORED) {
        return true;
    }
    *touched = 1;
    return false;
}

// Does the sphere touch the world?
// @fn 0x004D6780 eax(s0)
extern "C" int32_t Sphere_TestWorld_004D6780(ColSphere_t* sphere)
{
    int32_t touched = 0;
    ColSphere_t_CollectWorldSectors_004DDAC0(sphere);
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Sphere_ForAllWorldTriangles_0060EBE0(SectorWorld(sector), sector, sphere, (SphereTriangleCallback)SphereWorldCb_Test_004D6750, &touched);
        if (touched) {
            return 1;
        }
    }
    return 0;
}

// Is the point (the start of the line) inside the box? It takes the same arguments as
// Line_HitBox but does not use the last two.
// @fn 0x004D6920 eax(s0,s1,s2,s3)
extern "C" int32_t Box_ContainsPoint_004D6920(const Vec3* point, const ColBox_t* box, ColResult_t* result, float* distance)
{
    (void)result;
    (void)distance;
    if (box->min.x > point->x || box->max.x < point->x) {
        return 0;
    }
    if (box->min.z > point->z || box->max.z < point->z) {
        return 0;
    }
    if (box->min.y > point->y || box->max.y < point->y) {
        return 0;
    }
    return 1;
}

// Do the two spheres overlap?
// @fn 0x004D8540 eax(s0,s1)
extern "C" int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b)
{
    float reach = b->radius + a->radius;
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    return (double)reach * reach > Vec3_LengthSquared_0060DA30(&delta);
}

// @fn 0x004D91A0 eax(s0,s1)
extern "C" int32_t Sphere_ContainsPoint_004D91A0(const Vec3* point, const ColSphere_t* sphere)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, point, sphere);
    float distanceSq = Vec3_LengthSquared_0060DA30(&delta);
    if (distanceSq > (double)sphere->radius * sphere->radius) {
        return 0;
    }
    return 1;
}

// Does the sphere touch the triangle? If so, `closest` gets the nearest point of the triangle.
// @fn 0x004DA1E0 al(s0,s1,s2)
extern "C" bool Sphere_TestTriangle_004DA1E0(const ColTriangle_t* triangle, const ColSphere_t* sphere, Vec4* closest)
{
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    float distanceSq = 0.0f;
    Triangle_ClosestPoint_004D9B10(sphere, triangle, &distanceSq, &point);
    if (!(sphere->radiusSq > distanceSq)) {
        return false;
    }
    *closest = point;
    return true;
}

// How far along start..end the segment meets a sphere. Returns whether it does.
// @fn 0x004DA550 al(s0,s1,s2,s3,s4,s5)
extern "C" bool Ray_SphereFraction_004DA550(const Vec4* start, const Vec4* end, word_t unused, const Vec4* centre, float radius, float* fraction)
{
    (void)unused;
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, start, end);
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, centre, radius);
    return Line_SphereFraction_004D8730(&line, &sphere, fraction) != 0;
}

// Moves `point` to the nearest point on the triangle's edges.
// @fn 0x004DAB50 void(s0,s1)
extern "C" void Triangle_ClosestEdgePoint_004DAB50(const ColTriangle_t* triangle, Vec4* point)
{
    Vec4 edgePoints[3] = {};
    Triangle_ClosestPointsOnEdges_004DA3D0(triangle, point, edgePoints);
    PickNearestOfThree_004DA420(edgePoints, point);
}

// Tests a cylinder against the world triangles near its bounding sphere.
// @fn 0x004DAD00 eax(s0,s1)
extern "C" int32_t Cylinder_HitWorld_004DAD00(ColCylinder_t* cylinder, ColResult_t* result)
{
    g_ClosestCylinderDistance_00697098 = 100000000.0f;
    ClearResult(result);
    result->queryShape = cylinder;
    result->queryShapeType = QUERY_SHAPE_CYLINDER;
    result->hitShapeType = HIT_SHAPE_TRIANGLE;
    result->hitKind = HIT_KIND_WORLD;
    ColCylinder_t_CollectWorldSectors_004DED40(cylinder);
    // The bounding sphere inside the cylinder starts with a centre and a radius, like a ColSphere_t.
    ColSphere_t* bound = (ColSphere_t*)&cylinder->boundCentre;
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        Sphere_ForAllWorldTriangles_0060EBE0(SectorWorld(sector), sector, bound, (SphereTriangleCallback)CylinderWorldCb_004DABB0, result);
    }
    return result->hitShape != nullptr;
}

// ---- Line contacts ----

// @fn 0x004DADC0 void()
extern "C" void InitLineContacts_004DADC0()
{
    g_LineContacts_00705138 = (ColResult_t**)Mem_Alloc_00580ED0(MAX_LINE_CONTACTS * sizeof(ColResult_t*));
    for (uint32_t i = 0; i < MAX_LINE_CONTACTS; i++) {
        ColResult_t* contact = (ColResult_t*)Mem_Alloc_00580ED0(sizeof(ColResult_t));
        if (contact) {
            contact = (ColResult_t*)ColResult_t_Constructor_004DEB10(contact);
        }
        g_LineContacts_00705138[i] = contact;
    }
}

// Insertion sort, nearest first.
// @fn 0x004DAF40 void()
extern "C" void SortLineContacts_004DAF40()
{
    for (uint32_t i = 1; i < g_LineContactCount_0070513C; i++) {
        ColResult_t* contact = g_LineContacts_00705138[i];
        uint32_t slot = i;
        while (slot != 0 && !(contact->distance > g_LineContacts_00705138[slot - 1]->distance)) {
            g_LineContacts_00705138[slot] = g_LineContacts_00705138[slot - 1];
            slot--;
        }
        g_LineContacts_00705138[slot] = contact;
    }
}

// @fn 0x004DAFA0 void()
extern "C" void ClearLineContacts_004DAFA0()
{
    for (uint32_t i = 0; i < g_LineContactCount_0070513C; i++) {
        ClearResult(g_LineContacts_00705138[i]);
    }
    g_LineContactCount_0070513C = 0;
}

// @fn 0x004DB030 eax()
extern "C" int32_t HasLineContacts_004DB030()
{
    return g_LineContactCount_0070513C != 0;
}

// @fn 0x004DB310 void()
extern "C" void ShutdownLineContacts_004DB310()
{
    if (!g_LineContacts_00705138) {
        return;
    }
    for (uint32_t i = 0; i < MAX_LINE_CONTACTS; i++) {
        if (g_LineContacts_00705138[i]) {
            Mem_Free_00580EF0(g_LineContacts_00705138[i]);
        }
    }
    Mem_Free_00580EF0(g_LineContacts_00705138);
    g_LineContacts_00705138 = nullptr;
}

// ---- ColLineList_t ----

// Adds each line's nearest world hit to the line contacts. Nothing checks that the contact
// list still has room.
// @fn 0x004DB050 eax(ecx)
extern "C" int32_t ColLineList_t_CollideWorld_004DB050(ColLineList_t* self)
{
    int32_t hit = 0;
    for (uint32_t i = 0; i < self->count; i++) {
        float distance = NO_HIT_DISTANCE;
        ColResult_t* contact = g_LineContacts_00705138[g_LineContactCount_0070513C];
        ColLine_t* line = ColLineList_t_GetLine_004DB020(self, i);
        if (ColLine_t_FindWorldHit_004D5BC0(line, contact, &distance)) {
            g_LineContacts_00705138[g_LineContactCount_0070513C]->distance = distance;
            g_LineContactCount_0070513C += 1;
            hit = 1;
        }
    }
    return hit;
}

// @fn 0x004DB0E0 void(ecx,s0)
extern "C" void ColLineList_t_Alloc_004DB0E0(ColLineList_t* self, uint32_t count)
{
    self->lines = (ColLine_t*)NewArray(count, sizeof(ColLine_t), (void*)ColLine_t_ColLine_t_00414A60);
    self->count = count;
}

// A new list with as many lines, all empty. As in the original, running out of memory for the
// list itself crashes.
// @fn 0x004DB140 eax(ecx)
extern "C" ColLineList_t* ColLineList_t_CloneEmpty_004DB140(ColLineList_t* self)
{
    ColLineList_t* clone = (ColLineList_t*)Mem_Alloc_00580ED0(sizeof(ColLineList_t));
    if (clone) {
        clone->lines = nullptr;
        clone->count = 0;
        clone->transformed = 0;
    }
    ColLineList_t_Alloc_004DB0E0(clone, self->count);
    return clone;
}

// Sets this list to the source's lines moved by the matrix, unless that is done already.
// @fn 0x004DB170 void(ecx,s0,s1)
extern "C" void ColLineList_t_Transform_004DB170(ColLineList_t* self, ColLineList_t* source, Matrix* matrix)
{
    if (self->transformed) {
        return;
    }
    for (uint32_t i = 0; i < self->count; i++) {
        ColLine_t* from = ColLineList_t_GetLine_004DB020(source, i);
        ColLine_t* to = &self->lines[i];
        TransformPoints_005804B0(&Whole(to->Start), &Whole(from->Start), 1, matrix);
        TransformPoints_005804B0(&Whole(to->End), &Whole(from->End), 1, matrix);
        ColLine_t_UpdateDirection_00414CD0(to);
    }
    self->transformed = 1;
}

// Adds each line's nearest hit on the world or an entity to the line contacts. Nothing checks
// that the contact list still has room.
// @fn 0x004DB1F0 eax(ecx,s0)
extern "C" int32_t ColLineList_t_Collide_004DB1F0(ColLineList_t* self, uint32_t mask)
{
    int32_t hit = 0;
    for (uint32_t i = 0; i < self->count; i++) {
        float distance = NO_HIT_DISTANCE;
        ColResult_t* contact = g_LineContacts_00705138[g_LineContactCount_0070513C];
        ColLine_t* line = ColLineList_t_GetLine_004DB020(self, i);
        if (ColLine_t_FindClosestHit_004D6410(line, mask, contact, &distance)) {
            g_LineContacts_00705138[g_LineContactCount_0070513C]->distance = distance;
            g_LineContactCount_0070513C += 1;
            hit = 1;
        }
    }
    return hit;
}

// Does any line hit the world?
// @fn 0x004DB280 eax(ecx)
extern "C" int32_t ColLineList_t_TestWorld_004DB280(ColLineList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        if (ColLine_t_TestWorld_004D5630(ColLineList_t_GetLine_004DB020(self, i))) {
            return 1;
        }
    }
    return 0;
}

// Does any line hit an entity (by its bounding sphere)?
// @fn 0x004DB2C0 eax(ecx,s0)
extern "C" int32_t ColLineList_t_TestEntities_004DB2C0(ColLineList_t* self, uint32_t mask)
{
    for (uint32_t i = 0; i < self->count; i++) {
        if (ColLine_t_TestEntities_004D5F80(ColLineList_t_GetLine_004DB020(self, i), mask, 1, 1, 1)) {
            return 1;
        }
    }
    return 0;
}

// ---- ColPointList_t ----

// Sets this list to the source's points moved by the matrix, unless that is done already.
// @fn 0x004DB360 void(ecx,s0,s1)
extern "C" void ColPointList_t_Transform_004DB360(ColPointList_t* self, ColPointList_t* source, const Matrix* matrix)
{
    PointList* to = (PointList*)self;
    PointList* from = (PointList*)source;
    if (to->transformed) {
        return;
    }
    for (uint32_t i = 0; i < to->count; i++) {
        Vec3_TransformBy_00580410(&to->points[i], &from->points[i], matrix);
    }
    to->transformed = 1;
}

// @fn 0x004DB3B0 void(ecx,s0)
extern "C" void ColPointList_t_Alloc_004DB3B0(ColPointList_t* self, uint32_t count)
{
    PointList* list = (PointList*)self;
    list->points = (Vec4*)NewArray(count, sizeof(Vec4), (void*)Vec4Zero_00414A50);
    list->count = count;
}

// A new list with as many points, all zero. As in the original, running out of memory for the
// list itself crashes.
// @fn 0x004DB410 eax(ecx)
extern "C" ColPointList_t* ColPointList_t_CloneEmpty_004DB410(ColPointList_t* self)
{
    PointList* clone = (PointList*)Mem_Alloc_00580ED0(sizeof(PointList));
    if (clone) {
        clone->points = nullptr;
        clone->count = 0;
        clone->transformed = 0;
    }
    ColPointList_t_Alloc_004DB3B0((ColPointList_t*)clone, ((PointList*)self)->count);
    return (ColPointList_t*)clone;
}
