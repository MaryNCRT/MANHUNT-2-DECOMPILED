// Collision shapes: sphere lists, triangle meshes and single spheres and triangles, plus the
// lists that collect what they hit (sphere contacts, mesh contacts, query results).
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/World_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const uint32_t MAX_CONTACTS = 80;
static const uint32_t MAX_QUERY_RESULTS = 60;

enum {
    SHAPE_SPHERE = 1,
    SHAPE_TRIANGLE = 2,
    SHAPE_LINE = 6,
    SHAPE_IGNORED = 0xC,
};

// Which way a triangle faces most.
enum {
    AXIS_X_POSITIVE = 0,
    AXIS_X_NEGATIVE = 1,
    AXIS_Y_POSITIVE = 2,
    AXIS_Y_NEGATIVE = 3,
    AXIS_Z_POSITIVE = 4,
    AXIS_OTHER = 5,  // Z negative, or no axis clearly ahead
};

// Contact lists: arrays of pointers to preallocated results, and how many are in use
extern "C" ColResult_t** g_SphereContacts_00705140;
extern "C" uint32_t g_SphereContactCount_00705144;
extern "C" int32_t g_SphereContactsAveraged_00705148;  // the average is worked out once per set of contacts
extern "C" int32_t g_SphereContactState_00705150;      // cleared with the list; nothing in the game reads it, so the name is a guess (?)
extern "C" ColResult_t** g_MeshContacts_0070525C;
extern "C" uint32_t g_MeshContactCount_00705260;
extern "C" ColResult_t** g_QueryResults_00705268;
extern "C" uint32_t g_QueryResultCount_0070526C;

// World streaming
extern "C" StreamedLevelSector* g_CollectedSectors_00705270[64];
extern "C" int32_t g_CollectedSectorCount_00706370;
extern "C" int32_t g_SkipWorldLoadedCheck_00706380;  // set while LoadLevel (005C6670) runs
extern "C" bool g_IsLevelStreamed_00789461;

extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
extern "C" void Mem_Free_00580EF0(void* memory);
// @abi 0x004149D0 void(s0,s1,s2,s3)
extern "C" void VectorConstructorIterator_004149D0(void* array, uint32_t stride, int32_t count, void* constructor);

extern "C" void* Vec4Zero_00414A50(void* self);
extern "C" int32_t Vec3IsZero_0041A300(const Vec3* self);
extern "C" void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
extern "C" void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
extern "C" float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
extern "C" void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b);
extern "C" float Vec3_Length_0060DA40(const Vec3* v);
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D950 void(s0,s1,s2,s3)
extern "C" void Vec3_TransformPointArray_0060D950(Vec4* out, const Vec4* in, int32_t count, const Matrix* matrix);

extern "C" void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
extern "C" void* ColSphere_t_Constructor_00414AE0(void* self);  // constructor of ColSphere_t
extern "C" void ColTriangle_t_Constructor_004DE9F0(void* self);

// @abi 0x004DB640 eax(ecx,s0)
extern "C" ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DB020 eax(ecx,s0)
extern "C" ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x004D6780 eax(s0)
extern "C" int32_t Sphere_TestWorld_004D6780(ColSphere_t* sphere);
// @abi 0x004DE520 eax(ecx,s0)
extern "C" int32_t ColSphere_t_TestEntities_004DE520(ColSphere_t* self, uint32_t skipClasses);
// @abi 0x004DB650 eax(ecx)
extern "C" int32_t ColSphereList_t_CollideWorld_004DB650(ColSphereList_t* self);
// @abi 0x004DCA50 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColSphereList_t_CollideEntities_004DCA50(ColSphereList_t* self, uint32_t skipClasses, int32_t testMeshes, int32_t testShapes, ColSphere_t* bounds);
// @abi 0x004D8D40 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitTriangle_004D8D40(ColLine_t* line, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x004D88E0 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x004D85C0 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance);
// Only the low byte of the result is meaningful.
// @abi 0x004D9AF0 eax(s0,s1,s2)
extern "C" word_t SweptSphere_HitTriangleThunk_004D9AF0(ColSphere_t* sphere, const Vec4* sweep, ColTriangle_t* triangle);
// @abi 0x004D7BC0 eax(s0,s1,s2)
extern "C" int32_t Sphere_HitWorld_004D7BC0(ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x00586790 eax(s0)
extern "C" int32_t IsPointInLoadedSector_00586790(const Vec3* point);
// @abi 0x004DDAC0 void(ecx)
extern "C" void ColSphere_t_CollectWorldSectors_004DDAC0(ColSphere_t* self);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
extern "C" bool Sphere_ForAllWorldTriangles_0060EBE0(World_t* world, StreamedLevelSector* sector, ColSphere_t* sphere, void* callback, void* userData);
extern "C" bool SphereWorldCb_All_004DD9D0();  // only its address is used here
// @abi 0x004DE2E0 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly);

extern "C" void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self);
extern "C" void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self);

// Vectors here take 16 bytes and are copied whole, the fourth word included.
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

static inline void AllocResults(ColResult_t**& results, uint32_t capacity)
{
    results = (ColResult_t**)Mem_Alloc_00580ED0(capacity * sizeof(ColResult_t*));
    for (uint32_t i = 0; i < capacity; i++) {
        void* result = Mem_Alloc_00580ED0(sizeof(ColResult_t));
        if (result) {
            result = ColResult_t_Constructor_004DEB10((ColResult_t*)result);
        }
        results[i] = (ColResult_t*)result;
    }
}

static inline void FreeResults(ColResult_t**& results, uint32_t capacity)
{
    if (!results) {
        return;
    }
    for (uint32_t i = 0; i < capacity; i++) {
        if (results[i]) {
            Mem_Free_00580EF0(results[i]);
        }
    }
    Mem_Free_00580EF0(results);
    results = nullptr;
}

// Insertion sort, nearest first.
static inline void SortByDistance(ColResult_t** const& results, const uint32_t& count)
{
    for (uint32_t i = 1; i < count; i++) {
        ColResult_t* current = results[i];
        uint32_t slot = i;
        while (slot != 0) {
            ColResult_t* previous = results[slot - 1];
            if (current->distance > previous->distance) {
                break;
            }
            results[slot] = previous;
            slot--;
        }
        results[slot] = current;
    }
}

// Size of an array for operator new[]; all ones when it does not fit in 32 bits.
static inline uint32_t ArrayBytes(uint32_t count, uint32_t stride)
{
    uint64_t bytes = (uint64_t)count * stride;
    return bytes > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)bytes;
}

// new T[count] for a T with a constructor: the count is kept in the word before the array.
static inline void* NewArray(uint32_t count, uint32_t stride, void* constructor)
{
    uint32_t bytes = ArrayBytes(count, stride);
    uint32_t* block = (uint32_t*)Mem_Alloc_00580ED0(bytes > 0xFFFFFFFBu ? 0xFFFFFFFFu : bytes + 4);
    if (!block) {
        return nullptr;
    }
    *block = count;
    VectorConstructorIterator_004149D0(block + 1, stride, (int32_t)count, constructor);
    return block + 1;
}

// ---- Sphere contacts ----

// @fn 0x004DB440 void()
extern "C" void InitSphereContacts_004DB440()
{
    AllocResults(g_SphereContacts_00705140, MAX_CONTACTS);
}

// @fn 0x004DB490 void()
extern "C" void ClearSphereContacts_004DB490()
{
    for (uint32_t i = 0; i < g_SphereContactCount_00705144; i++) {
        ClearResult(g_SphereContacts_00705140[i]);
    }
    g_SphereContactCount_00705144 = 0;
    g_SphereContactsAveraged_00705148 = 0;
    g_SphereContactState_00705150 = 0;
}

// @fn 0x00434A82 eax()
extern "C" uint32_t GetSphereContactCount_00434A82()
{
    return g_SphereContactCount_00705144;
}

// Are there sphere contacts that count? A single one with an ignored shape does not.
// @fn 0x004DB590 eax()
extern "C" int32_t HasSphereContacts_004DB590()
{
    if (g_SphereContactCount_00705144 == 1) {
        return g_SphereContacts_00705140[0]->hitShapeType != SHAPE_IGNORED;
    }
    return g_SphereContactCount_00705144 != 0;
}

// ---- ColSphereList_t ----

// Remembers where the spheres are now.
// @fn 0x004DB5C0 void(ecx)
extern "C" void ColSphereList_t_SavePrevious_004DB5C0(ColSphereList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        ColSphere_t* sphere = &self->spheres[i];
        Whole(sphere->prevCentre) = Whole(sphere->centre);
    }
}

// Puts the spheres back where they were at the last SavePrevious.
// @fn 0x004DB600 void(ecx)
extern "C" void ColSphereList_t_RestorePrevious_004DB600(ColSphereList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        ColSphere_t* sphere = &self->spheres[i];
        Whole(sphere->centre) = Whole(sphere->prevCentre);
    }
}

// Does any of the spheres touch the world?
// @fn 0x004DB750 eax(ecx)
extern "C" int32_t ColSphereList_t_TestWorld_004DB750(ColSphereList_t* self)
{
    for (uint32_t i = 0; i < self->count; i++) {
        if (Sphere_TestWorld_004D6780(ColSphereList_t_GetSphere_004DB640(self, i))) {
            return 1;
        }
    }
    return 0;
}

// Does any of the spheres touch an entity? Entities of `skipClasses` are left out.
// @fn 0x004DB790 eax(ecx,s0)
extern "C" int32_t ColSphereList_t_TestEntities_004DB790(ColSphereList_t* self, uint32_t skipClasses)
{
    for (uint32_t i = 0; i < self->count; i++) {
        if (ColSphere_t_TestEntities_004DE520(ColSphereList_t_GetSphere_004DB640(self, i), skipClasses)) {
            return 1;
        }
    }
    return 0;
}

// Does any of the spheres touch the world or an entity?
// @fn 0x004DB7D0 eax(ecx,s0)
extern "C" int32_t ColSphereList_t_TestAnything_004DB7D0(ColSphereList_t* self, uint32_t skipClasses)
{
    if (ColSphereList_t_TestWorld_004DB750(self)) {
        return 1;
    }
    return ColSphereList_t_TestEntities_004DB790(self, skipClasses) != 0;
}

// Makes room for `count` spheres. An array already there is not freed.
// @fn 0x004DBA10 void(ecx,s0)
extern "C" void ColSphereList_t_Alloc_004DBA10(ColSphereList_t* self, uint32_t count)
{
    self->spheres = (ColSphere_t*)NewArray(count, sizeof(ColSphere_t), (void*)&ColSphere_t_Constructor_00414AE0);
    self->count = count;
}

// @fn 0x004DBA70 void()
extern "C" void ShutdownSphereContacts_004DBA70()
{
    FreeResults(g_SphereContacts_00705140, MAX_CONTACTS);
}

// Makes a list with as many spheres of the same sizes, all at the origin.
// @fn 0x004DBE00 eax(ecx)
extern "C" ColSphereList_t* ColSphereList_t_CloneEmpty_004DBE00(ColSphereList_t* self)
{
    ColSphereList_t* clone = (ColSphereList_t*)Mem_Alloc_00580ED0(sizeof(ColSphereList_t));
    if (clone) {
        clone->spheres = nullptr;
        clone->count = 0;
        clone->matrix = nullptr;
        clone->transformed = 0;
        AT(int32_t, clone, 0x10) = 0;
    }
    // without memory the original goes on with a null list and crashes too
    ColSphereList_t_Alloc_004DBA10(clone, self->count);
    for (uint32_t i = 0; i < self->count; i++) {
        float radius = self->spheres[i].radius;
        ColSphere_t* sphere = &clone->spheres[i];
        sphere->radius = radius;
        sphere->radiusSq = radius * radius;
    }
    return clone;
}

// Places the spheres of `source` in the world, unless that was already done.
// @fn 0x004DBE70 void(ecx,s0,s1)
extern "C" void ColSphereList_t_Transform_004DBE70(ColSphereList_t* self, ColSphereList_t* source, Matrix* matrix)
{
    if (self->transformed) {
        return;
    }
    self->matrix = matrix;
    for (uint32_t i = 0; i < self->count; i++) {
        ColSphere_t* local = ColSphereList_t_GetSphere_004DB640(source, i);
        ColSphere_t* world = &self->spheres[i];
        Vec3_TransformBy_00580410(&Whole(world->centre), &Whole(local->centre), matrix);
        world->radius = local->radius;
    }
    self->transformed = 1;
}

// Collects the contacts with entities near `bounds`, both with mesh and with simple shapes.
// @fn 0x004DCB20 eax(ecx,s0,s1)
extern "C" int32_t ColSphereList_t_CollideEntitiesDefault_004DCB20(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds)
{
    return ColSphereList_t_CollideEntities_004DCA50(self, skipClasses, 1, 1, bounds);
}

// Starts a new set of sphere contacts and fills it from the world and the entities near `bounds`.
// Returns whether there are any.
// @fn 0x004DCB40 eax(ecx,s0,s1)
extern "C" int32_t ColSphereList_t_Collide_004DCB40(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds)
{
    ClearSphereContacts_004DB490();
    ColSphereList_t_CollideWorld_004DB650(self);
    ColSphereList_t_CollideEntitiesDefault_004DCB20(self, skipClasses, bounds);
    return g_SphereContactCount_00705144 != 0;
}

// ---- Mesh contacts ----

// @fn 0x004DCB70 void()
extern "C" void InitMeshContacts_004DCB70()
{
    AllocResults(g_MeshContacts_0070525C, MAX_CONTACTS);
}

// @fn 0x004DCBC0 void()
extern "C" void ClearMeshContacts_004DCBC0()
{
    for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
        ClearResult(g_MeshContacts_0070525C[i]);
    }
    g_MeshContactCount_00705260 = 0;
}

// @fn 0x004DCC40 void()
extern "C" void SortMeshContacts_004DCC40()
{
    SortByDistance(g_MeshContacts_0070525C, g_MeshContactCount_00705260);
}

// ---- ColMesh_t ----

// Makes room for `count` triangles and their vertex numbers. Arrays already there are not freed.
// @fn 0x004DCCA0 void(ecx,s0)
extern "C" void ColMesh_t_AllocTriangles_004DCCA0(ColMesh_t* self, uint32_t count)
{
    ColTriangle_t* triangles = (ColTriangle_t*)NewArray(count, sizeof(ColTriangle_t), (void*)&ColTriangle_t_Constructor_004DE9F0);
    self->triangleCount = count;
    self->triangles = triangles;

    uint32_t indexCount = count * 3;
    int32_t* indices = (int32_t*)Mem_Alloc_00580ED0(ArrayBytes(indexCount, sizeof(int32_t)));
    AT(uint32_t, self, 0x18) = indexCount;
    self->indices = indices;
}

// Tests the line against every triangle; `result` keeps the last one Line_HitTriangle accepts.
// A shape already in `result` counts as a hit.
// @fn 0x004DCDC0 eax(ecx,s0,s1,s2)
extern "C" int32_t ColMesh_t_HitLine_004DCDC0(ColMesh_t* self, ColLine_t* line, ColResult_t* result, float* distance)
{
    for (uint32_t i = 0; i < self->triangleCount; i++) {
        if (Line_HitTriangle_004D8D40(line, &self->triangles[i], result, distance)) {
            result->queryShapeType = SHAPE_LINE;
            result->hitShapeType = SHAPE_TRIANGLE;
            result->distance = *distance;
            result->queryShape = line;
            result->hitShape = &self->triangles[i];
        }
    }
    return result->hitShape != nullptr;
}

// Makes room for `count` vertices. An array already there is not freed.
// @fn 0x004DCE40 void(ecx,s0)
extern "C" void ColMesh_t_AllocVertices_004DCE40(ColMesh_t* self, uint32_t count)
{
    self->vertices = NewArray(count, sizeof(Vec4), (void*)&Vec4Zero_00414A50);
    self->vertexCount = count;
}

// Points the triangles at their vertices and works out their planes again.
// @fn 0x004DCEA0 void(ecx)
extern "C" void ColMesh_t_RebuildTriangles_004DCEA0(ColMesh_t* self)
{
    for (uint32_t i = 0; i < self->triangleCount; i++) {
        const int32_t* indices = &self->indices[i * 3];
        Vec4* vertices = (Vec4*)self->vertices;
        ColTriangle_t* triangle = &self->triangles[i];
        Vec3* v0 = (Vec3*)&vertices[indices[0]];
        Vec3* v1 = (Vec3*)&vertices[indices[1]];
        Vec3* v2 = (Vec3*)&vertices[indices[2]];
        triangle->v1 = v1;
        triangle->v0 = v0;
        triangle->v2 = v2;
        ColTriangle_t_ComputeNormal_004DEA80(triangle);
        triangle->planeD = Vec3_Dot_0060D8E0(&triangle->normal, triangle->v0);
        ColTriangle_t_ComputeDominantAxis_004DE980(triangle);
    }
}

// Places the vertices of `source` in the world and rebuilds the triangles, unless that was
// already done.
// @fn 0x004DCF30 void(ecx,s0,s1)
extern "C" void ColMesh_t_Transform_004DCF30(ColMesh_t* self, ColMesh_t* source, Matrix* matrix)
{
    if (self->transformed) {
        return;
    }
    Vec3_TransformPointArray_0060D950((Vec4*)self->vertices, (Vec4*)source->vertices, (int32_t)self->vertexCount, matrix);
    ColMesh_t_RebuildTriangles_004DCEA0(self);
    self->transformed = 1;
}

// @fn 0x004DD4D0 void()
extern "C" void ShutdownMeshContacts_004DD4D0()
{
    FreeResults(g_MeshContacts_0070525C, MAX_CONTACTS);
}

// ---- Query results ----

// @fn 0x004DD760 void()
extern "C" void InitQueryResults_004DD760()
{
    AllocResults(g_QueryResults_00705268, MAX_QUERY_RESULTS);
}

// Empties the list. Only the hit shape of each result is reset.
// @fn 0x004DD7B0 void()
extern "C" void ClearQueryResults_004DD7B0()
{
    for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
        g_QueryResults_00705268[i]->hitShape = nullptr;
    }
    g_QueryResultCount_0070526C = 0;
}

// @fn 0x004DD7E0 void()
extern "C" void SortQueryResults_004DD7E0()
{
    SortByDistance(g_QueryResults_00705268, g_QueryResultCount_0070526C);
}

// @fn 0x004DD840 void()
extern "C" void ShutdownQueryResults_004DD840()
{
    FreeResults(g_QueryResults_00705268, MAX_QUERY_RESULTS);
}

// ---- ColSphere_t ----

// Does the sphere hit the triangle when it moves along `sweep`? The original also passes
// `time` on, but the function it calls takes three arguments and never sees it.
// @fn 0x004DD8A0 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphere_t_SweepTriangle_004DD8A0(ColSphere_t* self, const Vec4* sweep, ColTriangle_t* triangle, float* /*time*/)
{
    return (uint8_t)SweptSphere_HitTriangleThunk_004D9AF0(self, sweep, triangle);
}

// Finds the first of the lines that hits this sphere.
// @fn 0x004DD8C0 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphere_t_HitLineList_004DD8C0(ColSphere_t* self, ColLineList_t* lines, ColResult_t* result, float* distance)
{
    for (uint32_t i = 0; i < lines->count; i++) {
        if (Line_HitSphere_004D88E0(ColLineList_t_GetLine_004DB020(lines, i), self, result, distance)) {
            result->queryShape = self;
            result->queryShapeType = SHAPE_SPHERE;
            result->hitShape = ColLineList_t_GetLine_004DB020(lines, i);
            result->hitShapeType = SHAPE_LINE;
            result->distance = *distance;
            return 1;
        }
    }
    return 0;
}

// Finds the first of the spheres that touches this one.
// @fn 0x004DD940 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphere_t_HitSphereList_004DD940(ColSphere_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance)
{
    for (uint32_t i = 0; i < spheres->count; i++) {
        if (Sphere_HitSphere_004D85C0(self, ColSphereList_t_GetSphere_004DB640(spheres, i), result, distance)) {
            result->queryShape = self;
            result->queryShapeType = SHAPE_SPHERE;
            result->hitShape = ColSphereList_t_GetSphere_004DB640(spheres, i);
            result->hitShapeType = SHAPE_SPHERE;
            result->distance = *distance;
            return 1;
        }
    }
    return 0;
}

// @fn 0x004DD9B0 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_HitWorld_004DD9B0(ColSphere_t* self, ColResult_t* result, float* distance)
{
    return Sphere_HitWorld_004D7BC0(self, result, distance);
}

// Is the piece of the world around the sphere's centre in memory?
// @fn 0x004DDBF0 eax(ecx)
extern "C" int32_t ColSphere_t_IsWorldLoadedHere_004DDBF0(ColSphere_t* self)
{
    if (g_SkipWorldLoadedCheck_00706380 != 0 || !g_IsLevelStreamed_00789461) {
        return 1;
    }
    return IsPointInLoadedSector_00586790(&self->centre) != 0;
}

// Collects the triangles the sphere hits when it moves along `sweep`, last triangle first.
// Appends to `hits` and adds to `hitCount`. Returns whether there were any.
// @fn 0x004DDC20 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t ColSphere_t_SweepTriangles_004DDC20(ColSphere_t* self, word_t /*unused*/, int32_t triangleCount, ColTriangle_t* triangles,
                                                       const Vec4* sweep, ColTriangle_t** hits, int32_t* hitCount)
{
    float time = 1.0f;
    bool hitAny = false;
    ColTriangle_t* triangle = triangles + triangleCount;
    for (int32_t left = triangleCount; left != 0; left--) {
        Vec4 sweepCopy = *sweep;
        triangle--;
        if (ColSphere_t_SweepTriangle_004DD8A0(self, &sweepCopy, triangle, &time)) {
            hits[*hitCount] = triangle;
            *hitCount += 1;
            hitAny = true;
        }
    }
    return hitAny;
}

// Adds every world triangle the sphere touches to the query results. Returns whether any came in.
// @fn 0x004DE0E0 eax(ecx)
extern "C" int32_t ColSphere_t_HitWorldAll_004DE0E0(ColSphere_t* self)
{
    if (!ColSphere_t_IsWorldLoadedHere_004DDBF0(self)) {
        return 0;
    }
    ColSphere_t_CollectWorldSectors_004DDAC0(self);
    uint32_t countBefore = g_QueryResultCount_0070526C;
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        StreamedLevelSector* sector = g_CollectedSectors_00705270[i];
        Sphere_ForAllWorldTriangles_0060EBE0((World_t*)sector->firstWorld, sector, self, (void*)&SphereWorldCb_All_004DD9D0, self);
    }
    return countBefore < g_QueryResultCount_0070526C;
}

// Fills the query results with the world triangles the sphere touches.
// @fn 0x004DE150 eax(ecx)
extern "C" int32_t ColSphere_t_FindWorldHits_004DE150(ColSphere_t* self)
{
    ClearQueryResults_004DD7B0();
    return ColSphere_t_HitWorldAll_004DE0E0(self) != 0;
}

// Fills the query results with the entities the sphere touches and the nearest hit on the world.
// `boundsOnly`: touching an entity's bounding sphere is enough.
// The original does not check that there is room left for the world hit.
// @fn 0x004DE920 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_FindAllHits_004DE920(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly)
{
    int32_t hitEntity = ColSphere_t_FindEntityHits_004DE2E0(self, skipClasses, boundsOnly);
    float distance = NO_HIT_DISTANCE;
    int32_t hitWorld = ColSphere_t_HitWorld_004DD9B0(self, g_QueryResults_00705268[g_QueryResultCount_0070526C], &distance);
    if (hitWorld) {
        g_QueryResultCount_0070526C += 1;
    }
    return hitEntity || hitWorld;
}

// ---- ColTriangle_t ----

// Notes which axis the normal follows most, so that tests can work in two dimensions.
// @fn 0x004DE980 void(ecx)
extern "C" void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self)
{
    const float THRESHOLD = 0.5673502683639526f;  // a little under 1/sqrt(3)
    if (self->normal.y >= THRESHOLD) {
        self->dominantAxis = AXIS_Y_POSITIVE;
    } else if (self->normal.y <= -THRESHOLD) {
        self->dominantAxis = AXIS_Y_NEGATIVE;
    } else if (self->normal.x >= THRESHOLD) {
        self->dominantAxis = AXIS_X_POSITIVE;
    } else if (self->normal.x <= -THRESHOLD) {
        self->dominantAxis = AXIS_X_NEGATIVE;
    } else if (self->normal.z >= THRESHOLD) {
        self->dominantAxis = AXIS_Z_POSITIVE;
    } else {
        self->dominantAxis = AXIS_OTHER;
    }
}

// Sets the corners and the normal. A zero normal becomes straight up.
// @fn 0x004DEA10 void(ecx,s0,s1,s2,s3)
extern "C" void ColTriangle_t_Set_004DEA10(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2, const Vec4* plane)
{
    self->v0 = v0;
    self->v1 = v1;
    self->v2 = v2;
    self->normal.x = plane->x;
    self->normal.y = plane->y;
    self->normal.z = plane->z;
    self->planeD = plane->w;  // replaced below
    if (Vec3IsZero_0041A300(&self->normal)) {
        self->normal.y = 1.0f;
    }
    self->planeD = Vec3_Dot_0060D8E0(&self->normal, self->v0);
    ColTriangle_t_ComputeDominantAxis_004DE980(self);
}

// Works out the unit normal from the corners. A triangle without area gets one straight up.
// @fn 0x004DEA80 void(ecx)
extern "C" void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self)
{
    Vec3 edge1;
    Vec3 edge2;
    Vec3_Sub_0060D830(&edge1, self->v1, self->v0);
    Vec3_Sub_0060D830(&edge2, self->v2, self->v0);
    Vec3_Cross_0060D910(&self->normal, &edge2, &edge1);
    if (Vec3IsZero_0041A300(&self->normal)) {
        self->normal.y = 1.0f;
    }
    if (!Vec3IsZero_0041A300(&self->normal)) {
        double length = Vec3_Length_0060DA40(&self->normal);
        Vec3_Scale_0060D860(&self->normal, &self->normal, (float)(1.0 / length));
    }
}
