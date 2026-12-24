// Collision of whole shape lists: sphere lists, meshes and cylinders against the world, the
// entities near them and each other, and the contact lists these tests fill.
//
// Distances in results are mostly squared. "Skipped classes" are bits of
// CTypeData::collisionMask that make a query pass over an entity.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColCylinderList_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/World_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float NEARLY_ZERO = 1e-5f;
static const int32_t MAX_QUERY_RESULTS = 60;
static const int32_t MAX_COLLISION_TRIANGLES = 1200;

enum {
    MATERIAL_IGNORED = 0x10,  // spheres and cylinders go through it
    ENTITY_MESH_COLLISION = 8,
    SECTOR_READY = 4,
    COLLECTED_SECTORS_SIZE = 64,
    SHAPE_SPHERE = 1,
    SHAPE_TRIANGLE = 2,
    HIT_KIND_WORLD = 10,
};

// Entities of this class are not collided with meshes. No EC_ name in ParseEntityClass gives this
// value (collectables are 0x1001), so what it stands for is unknown (?).
static const uint32_t CLASS_IGNORED_BY_MESHES = 0x8000001;

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

extern "C" {
// Contact lists: arrays of pointers to preallocated results, and how many are in use
extern ColResult_t** g_LineContacts_00705138;
extern uint32_t g_LineContactCount_0070513C;
extern ColResult_t** g_SphereContacts_00705140;
extern uint32_t g_SphereContactCount_00705144;
extern uint32_t g_MeshContactCount_00705260;
extern ColResult_t** g_QueryResults_00705268;
extern int32_t g_QueryResultCount_0070526C;

// World streaming, and the sectors near the shape being tested
extern StreamedLevelSector* g_CollectedSectors_00705270[];
extern int32_t g_CollectedSectorCount_00706370;
extern bool g_IsLevelStreamed_00789461;
extern StreamedLevelSectorManager* g_SectorManager_00789464;
extern StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming

// Cylinder against world triangles
extern float g_ClosestCylinderDistance_00697098;
extern WorldTriangle g_ClosestCylinderTriangle_007050A0;
extern ColResult_t g_CylinderWorldResult_007050E0;
extern uint32_t g_CylinderWorldResultInit_00705134;
extern ColResult_t g_CylinderMeshResult_007063C8;

// Moving spheres
extern float g_SweepLength_0070637C;  // also the hit distance in SphereWorldCb_All
extern Vec4 g_SweepVelocity_00706384;
extern ColTriangle_t g_SphereWorldTriangle_00706394;
extern float g_FrameTime_006ECE68;  // seconds

extern const Vec4 g_AxisY_006B3228;

// Triangles collected for the camera
extern ColTriangle_t* g_CollisionTriangles_0076F2C4;
extern int32_t g_CollisionTriangleCount_0076F2D0;
extern int32_t g_CollisionTrianglePeak_0076F2D4;  // most triangles so far
extern int32_t g_CollisionMeshCount_0076F328;
extern ColMesh_t* g_CollisionMeshes_0076F32C[];

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
void Sub_00635C20();  // destructor of g_CylinderWorldResult, does nothing

// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x004DE9F0 eax(ecx)
void* ColTriangle_t_Constructor_004DE9F0(ColTriangle_t* self);
// @abi 0x004DEA10 void(ecx,s0,s1,s2,s3)
void ColTriangle_t_Set_004DEA10(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2, const Vec4* plane);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004A17C0 eax(ecx,s0)
CSphere_t* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, CSphere_t* other);

// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x0042C173 void(ecx,s0)
void ColSphereList_t_CollideEntity_0042C173(ColSphereList_t* self, CEntity* entity);
// @abi 0x004DD9B0 eax(ecx,s0,s1)
int32_t ColSphere_t_HitWorld_004DD9B0(ColSphere_t* self, ColResult_t* result, float* distance);
// @abi 0x004DD8A0 eax(ecx,s0,s1,s2)
int32_t ColSphere_t_SweepTriangle_004DD8A0(ColSphere_t* self, const Vec4* sweep, ColTriangle_t* triangle, float* time);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
// @abi 0x004D85C0 eax(s0,s1,s2,s3)
int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance);
// @abi 0x004D67E0 eax(s0,s1)
int32_t Sphere_IntersectsBox_004D67E0(const ColSphere_t* sphere, const ColBox_t* box);
// @abi 0x004D6BB0 eax(s0,s1,s2,s3)
int32_t Sphere_HitBox_004D6BB0(const ColSphere_t* sphere, const ColBox_t* box, ColResult_t* result, float* distance);
// @abi 0x0041F086 eax(s0,s1,s2,s3)
int32_t Sphere_HitTriangle_0041F086(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x0041EE27 eax(s0,s1,s2,s3)
int32_t Sphere_HitTriangleFast_0041EE27(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x004D9200 eax(s0,s1,s2,s3)
int32_t Cylinder_HitSphere_004D9200(ColSphere_t* sphere, ColCylinder_t* cylinder, ColResult_t* result, float* distance);
// Fills only the point of the result.
// @abi 0x004DA8F0 eax(s0,s1,s2)
int32_t Cylinder_HitTriangle_004DA8F0(ColTriangle_t* triangle, ColCylinder_t* cylinder, ColResult_t* result);

// @abi 0x004DCE40 void(ecx,s0)
void ColMesh_t_AllocVertices_004DCE40(ColMesh_t* self, uint32_t count);
// @abi 0x004DCCA0 void(ecx,s0)
void ColMesh_t_AllocTriangles_004DCCA0(ColMesh_t* self, uint32_t count);
// @abi 0x004DCEA0 void(ecx)
void ColMesh_t_RebuildTriangles_004DCEA0(ColMesh_t* self);
// @abi 0x004DCF30 void(ecx,s0,s1)
void ColMesh_t_Transform_004DCF30(ColMesh_t* self, ColMesh_t* source, Matrix* matrix);
// @abi 0x004DCBC0 void()
void ClearMeshContacts_004DCBC0();
// @abi 0x004DCC40 void()
void SortMeshContacts_004DCC40();
// @abi 0x004DCF70 eax(ecx,s0,s1,s2)
int32_t CollideEntityWithMesh_004DCF70(ColMesh_t* self, CEntity* entity, ColSphere_t* bounds, const Matrix* matrix);

// @abi 0x004E7C00 void(ecx,s0)
void EntityList_t_CollectInSphere_004E7C00(EntityList_t* self, const ColSphere_t* sphere);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);

// Defined further down.
ColMesh_t* ColMesh_t_Clone_004DD520(ColMesh_t* self);
Vec4* ColSphere_t_BeginSweep_004DDE70(ColSphere_t* sphere);
int32_t ColMesh_t_HitSphere_004DCD20(ColMesh_t* self, ColSphere_t* sphere, ColResult_t* result, float* distance);
}

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline ColArchetype_t* CollisionInstance(CEntity* entity)
{
    return ((CColData*)entity->collisionObject)->instance;
}

static inline uint32_t CollisionMask(CEntity* entity)
{
    return ((CTypeData*)entity->typeData)->collisionMask;
}

static inline bool IsIgnoredMaterial(const void* material)
{
    return material && *(const int16_t*)material == MATERIAL_IGNORED;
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

static inline void FreeEntityList(EntityList_t& entities)
{
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
}

static inline bool IsNearlyZero(const Vec4& v)
{
    return (float)fabs(v.x) <= NEARLY_ZERO && (float)fabs(v.y) <= NEARLY_ZERO && (float)fabs(v.z) <= NEARLY_ZERO;
}

// Empties the list of touched sectors. Without streaming the level's only sector goes in and
// there is nothing left to look for; then the result is false.
static inline bool BeginSectorCollection()
{
    memset(g_CollectedSectors_00705270, 0, COLLECTED_SECTORS_SIZE * sizeof(g_CollectedSectors_00705270[0]));
    g_CollectedSectorCount_00706370 = 0;
    if (!g_IsLevelStreamed_00789461) {
        g_CollectedSectors_00705270[0] = g_LevelSector_00789468;
        g_CollectedSectorCount_00706370 = 1;
        return false;
    }
    return true;
}

static inline ColBox_t SectorBox(const StreamedLevelSector* sector)
{
    const World_t* world = (const World_t*)sector->firstWorld;
    ColBox_t box;
    Whole(box.max) = *(const Vec4*)world->boxMax;
    Whole(box.min) = *(const Vec4*)world->boxMin;
    return box;
}

static inline void AddTouchedSector(StreamedLevelSector* sector)
{
    g_CollectedSectors_00705270[g_CollectedSectorCount_00706370] = sector;
    g_CollectedSectorCount_00706370 += 1;
}

// Moves `point` to the nearest of three candidates.
// @fn 0x004DA420 void(s0,s1)
extern "C" void PickNearestOfThree_004DA420(const Vec4* candidates, Vec4* point)
{
    float distanceSq[3];
    for (int32_t i = 0; i < 3; i++) {
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&offset, point, &candidates[i]);
        distanceSq[i] = Vec3_LengthSquared_0060DA30(&offset);
    }

    int32_t nearest = distanceSq[1] > distanceSq[0] ? 0 : 1;
    if (!(distanceSq[2] > distanceSq[nearest])) {
        nearest = 2;
    }
    *point = candidates[nearest];
}

// World callback: keeps a triangle the cylinder touches. The triangle is copied to a static,
// and the result's entity field points to that copy.
// The height compared with the closest value so far is the one already in the result, not the
// new hit's. Cylinder_HitWorld starts with 1e8 there and a cleared result, so the test looks
// as if it can never pass (?). Kept as it is.
// @fn 0x004DABB0 al(s0,s1,s2)
extern "C" bool CylinderWorldCb_004DABB0(ColSphere_t* /*bound*/, ColTriHit_t* hit, ColResult_t* result)
{
    if (IsIgnoredMaterial(hit->material)) {
        return true;
    }
    if (!(g_CylinderWorldResultInit_00705134 & 1)) {
        g_CylinderWorldResultInit_00705134 |= 1;
        ColResult_t_Constructor_004DEB10(&g_CylinderWorldResult_007050E0);
        atexit(Sub_00635C20);
    }

    ColTriangle_t triangle;
    ColTriangle_t_Constructor_004DE9F0(&triangle);
    WorldTriangle* worldTriangle = (WorldTriangle*)hit->point;
    ColTriangle_t_Set_004DEA10(&triangle, worldTriangle->vertices[2], worldTriangle->vertices[1], worldTriangle->vertices[0], &worldTriangle->plane);
    if (!Cylinder_HitTriangle_004DA8F0(&triangle, (ColCylinder_t*)result->queryShape, &g_CylinderWorldResult_007050E0)) {
        return true;
    }
    if (!(g_ClosestCylinderDistance_00697098 < result->point.y)) {
        return true;
    }

    g_ClosestCylinderDistance_00697098 = g_CylinderWorldResult_007050E0.point.y;
    g_ClosestCylinderTriangle_007050A0 = *(const WorldTriangle*)hit->point;
    result->entity = (CEntity*)&g_ClosestCylinderTriangle_007050A0;
    result->hitKind = HIT_KIND_WORLD;
    result->triangleIndex = ((const WorldTriangle*)hit->point)->index;
    result->worldSector = hit->sector;
    Whole(result->point) = Whole(g_CylinderWorldResult_007050E0.point);
    result->worldAtomic = hit->world;
    result->distance = g_ClosestCylinderDistance_00697098;
    result->hitShape = hit->point;
    return true;
}

// Adds a contact at `point` facing straight up, with no shape or entity. The original does not
// check that there is room left.
// @fn 0x004DAE00 void(s0)
extern "C" void AddLineContact_004DAE00(const Vec4* point)
{
    ColResult_t* contact = g_LineContacts_00705138[g_LineContactCount_0070513C];
    Whole(contact->point) = *point;
    Whole(contact->normal) = g_AxisY_006B3228;
    contact->distance = 1.0f;
    contact->queryShape = nullptr;
    contact->queryShapeType = 0;
    contact->hitShape = nullptr;
    contact->hitShapeType = 0;
    contact->entity = nullptr;
    contact->hitKind = 0;
    contact->noResponse = 0;
    contact->worldSector = nullptr;
    contact->triangleIndex = -1;
    contact->worldAtomic = nullptr;
    g_LineContactCount_0070513C += 1;
}

// ---- Sphere lists ----

// Adds the nearest world hit of each sphere to the sphere contacts. Returns whether there are
// any contacts, earlier ones included.
// @fn 0x004DB650 eax(ecx)
extern "C" int32_t ColSphereList_t_CollideWorld_004DB650(ColSphereList_t* self)
{
    float distance = NO_HIT_DISTANCE;
    for (uint32_t i = 0; i < self->count; i++) {
        ColResult_t* contact = g_SphereContacts_00705140[g_SphereContactCount_00705144];
        if (ColSphere_t_HitWorld_004DD9B0(ColSphereList_t_GetSphere_004DB640(self, i), contact, &distance)) {
            contact = g_SphereContacts_00705140[g_SphereContactCount_00705144];
            contact->hitShapeType = SHAPE_TRIANGLE;
            contact->queryShapeType = SHAPE_SPHERE;
            contact->hitKind = HIT_KIND_WORLD;
            contact->queryShape = ColSphereList_t_GetSphere_004DB640(self, i);
            contact->distance = distance;
            contact->noResponse = 1;
            distance = NO_HIT_DISTANCE;
            g_SphereContactCount_00705144 += 1;
        }
    }
    return g_SphereContactCount_00705144 != 0;
}

// Tests every sphere against every sphere of `other`; the result names the nearest pair.
// Points and normals of all hits are summed up in the result, but at the end the point and
// normal of the last test overwrite the sums, as in the original.
// @fn 0x004DB800 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphereList_t_CollideSphereList_004DB800(ColSphereList_t* self, ColSphereList_t* other, ColResult_t* result, float* distance)
{
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    for (uint32_t i = 0; i < self->count; i++) {
        for (uint32_t j = 0; j < other->count; j++) {
            float hitDistance = NO_HIT_DISTANCE;
            ColSphere_t* otherSphere = ColSphereList_t_GetSphere_004DB640(other, j);
            ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self, i);
            if (!Sphere_HitSphere_004D85C0(sphere, otherSphere, &hit, &hitDistance)) {
                continue;
            }
            Vec3_Add_0060D800(&result->point, &result->point, &hit.point);
            Vec3_Add_0060D800(&result->normal, &result->normal, &hit.normal);
            if (*distance > hitDistance) {
                result->hitShape = ColSphereList_t_GetSphere_004DB640(other, j);
                result->queryShape = ColSphereList_t_GetSphere_004DB640(self, i);
                *distance = hitDistance;
            }
        }
    }

    if (!result->hitShape) {
        return 0;
    }
    Whole(result->point) = Whole(hit.point);
    Whole(result->normal) = Whole(hit.normal);
    result->hitShapeType = SHAPE_SPHERE;
    result->queryShapeType = SHAPE_SPHERE;
    return 1;
}

// Nearest hit of the spheres on the cylinders, if it is nearer than `distance`.
// @fn 0x004DB940 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphereList_t_CollideCylinderList_004DB940(ColSphereList_t* self, ColCylinderList_t* cylinders, ColResult_t* result, float* distance)
{
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    int32_t found = 0;
    for (uint32_t i = 0; i < self->count; i++) {
        for (uint32_t j = 0; j < cylinders->count; j++) {
            float hitDistance = NO_HIT_DISTANCE;
            ColCylinder_t* cylinder = &cylinders->cylinders[j];
            if (Cylinder_HitSphere_004D9200(ColSphereList_t_GetSphere_004DB640(self, i), cylinder, &hit, &hitDistance) &&
                *distance > hitDistance) {
                found = 1;
                CopyStruct54_004945B0(result, &hit);
                *distance = hitDistance;
            }
        }
    }
    return found;
}

// Works out the box around all spheres. Stores its size in `size` and returns that; the
// corners go to `min` and `max` if both are given.
// @fn 0x004DC890 eax(ecx,s0,s1,s2)
extern "C" Vec4* ColSphereList_t_GetBounds_004DC890(ColSphereList_t* self, Vec4* size, Vec4* min, Vec4* max)
{
    Vec4 low = Whole(ColSphereList_t_GetSphere_004DB640(self, 0)->centre);
    Vec4 high = Whole(ColSphereList_t_GetSphere_004DB640(self, 0)->centre);
    uint32_t count = self->count;
    for (uint32_t i = 0; i < count; i++) {
        Vec3 centre = ColSphereList_t_GetSphere_004DB640(self, i)->centre;
        double radius = ColSphereList_t_GetSphere_004DB640(self, i)->radius;
        if (low.x > centre.x - radius) {
            low.x = (float)(centre.x - radius);
        }
        if (low.y > centre.y - radius) {
            low.y = (float)(centre.y - radius);
        }
        if (low.z > centre.z - radius) {
            low.z = (float)(centre.z - radius);
        }
        if (high.x < centre.x + radius) {
            high.x = (float)(centre.x + radius);
        }
        if (high.y < centre.y + radius) {
            high.y = (float)(centre.y + radius);
        }
        if (high.z < centre.z + radius) {
            high.z = (float)(centre.z + radius);
        }
    }

    if (min && max) {
        *min = low;
        *max = high;
    }
    *size = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(size, &high, &low);
    return size;
}

// Collides the spheres with the entities near `bounds`. `testMeshes` lets entities with mesh
// collision take part, `testShapes` all others. Returns whether there are any sphere contacts,
// earlier ones included.
// @fn 0x004DCA50 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColSphereList_t_CollideEntities_004DCA50(ColSphereList_t* self, uint32_t skipClasses, int32_t testMeshes, int32_t testShapes, ColSphere_t* bounds)
{
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, bounds);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (CollisionMask(entity) & skipClasses) {
            continue;
        }
        if (!((entity->flags & ENTITY_MESH_COLLISION) ? testMeshes : testShapes)) {
            continue;
        }
        CColData* colData = (CColData*)entity->collisionObject;
        ColArchetype_t* instance = colData->instance;
        int32_t isNear;
        if (instance->mesh && colData->useBoxTest) {
            isNear = Sphere_IntersectsBox_004D67E0(bounds, instance->box);
        } else {
            isNear = Sphere_TestSphere_004D8540(bounds, instance->boundSphere);
        }
        if (isNear) {
            ColSphereList_t_CollideEntity_0042C173(self, entity);
        }
    }
    int32_t hasContacts = g_SphereContactCount_00705144 != 0;
    FreeEntityList(entities);
    return hasContacts;
}

// ---- Meshes ----

// Tests the sphere against every triangle; `result` keeps the last one that is accepted. A
// sphere that moved further than its radius uses the test for fast spheres. A shape already in
// `result` counts as a hit.
// @fn 0x004DCD20 eax(ecx,s0,s1,s2)
extern "C" int32_t ColMesh_t_HitSphere_004DCD20(ColMesh_t* self, ColSphere_t* sphere, ColResult_t* result, float* distance)
{
    ColSphere_t_BeginSweep_004DDE70(sphere);
    for (uint32_t i = 0; i < self->triangleCount; i++) {
        int32_t isHit;
        if (sphere->radius < g_SweepLength_0070637C) {
            isHit = Sphere_HitTriangleFast_0041EE27(sphere, &self->triangles[i], result, distance);
        } else {
            isHit = Sphere_HitTriangle_0041F086(sphere, &self->triangles[i], result, distance);
        }
        if (isHit) {
            result->queryShapeType = SHAPE_SPHERE;
            result->hitShapeType = SHAPE_TRIANGLE;
            result->distance = *distance;
            result->queryShape = sphere;
            result->hitShape = &self->triangles[i];
        }
    }
    return result->hitShape != nullptr;
}

// Stores the size of the box around the vertices in `size` and returns that.
// @fn 0x004DD3B0 eax(ecx,s0)
extern "C" Vec4* ColMesh_t_ComputeCentre_004DD3B0(ColMesh_t* self, Vec4* size)
{
    const Vec4* vertices = (const Vec4*)self->vertices;
    uint32_t count = self->vertexCount;
    Vec4 low = vertices[0];
    Vec4 high = vertices[0];
    for (uint32_t i = 0; i < count; i++) {
        float x = vertices[i].x;
        float y = vertices[i].y;
        float z = vertices[i].z;
        if (low.x > x) {
            low.x = x;
        }
        if (low.y > y) {
            low.y = y;
        }
        if (low.z > z) {
            low.z = z;
        }
        if (high.x < x) {
            high.x = x;
        }
        if (high.y < y) {
            high.y = y;
        }
        if (high.z < z) {
            high.z = z;
        }
    }
    *size = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(size, &high, &low);
    return size;
}

// Makes a copy with its own vertices and vertex numbers. The original rebuilds the triangles
// of the source instead of the copy's, so those stay empty until ColMesh_t_Transform.
// @fn 0x004DD520 eax(ecx)
extern "C" ColMesh_t* ColMesh_t_Clone_004DD520(ColMesh_t* self)
{
    ColMesh_t* copy = (ColMesh_t*)Mem_Alloc_00580ED0(sizeof(ColMesh_t));
    if (copy) {
        *copy = ColMesh_t{};
    }
    ColMesh_t_AllocVertices_004DCE40(copy, self->vertexCount);
    ColMesh_t_AllocTriangles_004DCCA0(copy, self->triangleCount);
    for (uint32_t i = 0; i < self->vertexCount; i++) {
        ((Vec4*)copy->vertices)[i] = ((const Vec4*)self->vertices)[i];
    }
    for (uint32_t i = 0; i < self->indexCount; i++) {
        copy->indices[i] = self->indices[i];
    }
    ColMesh_t_RebuildTriangles_004DCEA0(self);
    return copy;
}

// Fills the mesh contacts with the entities near `bounds` that have collision spheres.
// `matrix` places the mesh in the world. Returns whether there are any contacts.
// @fn 0x004DD5D0 eax(ecx,s0,s1)
extern "C" int32_t ColMesh_t_CollideCharacters_004DD5D0(ColMesh_t* self, ColSphere_t* bounds, const Matrix* matrix)
{
    ClearMeshContacts_004DCBC0();
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, bounds);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        ColArchetype_t* instance = CollisionInstance(entity);
        if (instance->spheres && (entity->classFlags & CLASS_IGNORED_BY_MESHES) != CLASS_IGNORED_BY_MESHES &&
            Sphere_TestSphere_004D8540(bounds, instance->boundSphere)) {
            CollideEntityWithMesh_004DCF70(self, entity, bounds, matrix);
        }
    }
    SortMeshContacts_004DCC40();
    int32_t hasContacts = g_MeshContactCount_00705260 != 0;
    FreeEntityList(entities);
    return hasContacts;
}

// The same, but passes over the entities of `skipClasses`.
// @fn 0x004DD690 eax(ecx,s0,s1,s2)
extern "C" int32_t ColMesh_t_CollideEntities_004DD690(ColMesh_t* self, uint32_t skipClasses, ColSphere_t* bounds, Matrix* matrix)
{
    ClearMeshContacts_004DCBC0();
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, bounds);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if ((CollisionMask(entity) & skipClasses) || (entity->classFlags & CLASS_IGNORED_BY_MESHES) == CLASS_IGNORED_BY_MESHES) {
            continue;
        }
        ColArchetype_t* instance = CollisionInstance(entity);
        if (instance->spheres && Sphere_TestSphere_004D8540(bounds, instance->boundSphere)) {
            CollideEntityWithMesh_004DCF70(self, entity, bounds, matrix);
        }
    }
    SortMeshContacts_004DCC40();
    int32_t hasContacts = g_MeshContactCount_00705260 != 0;
    FreeEntityList(entities);
    return hasContacts;
}

// ---- Spheres ----

// World callback: adds the triangle to the query results if the sphere touches it. Returns
// false, which ends the query, once the list is full.
// @fn 0x004DD9D0 al(s0,s1,s2)
extern "C" bool SphereWorldCb_All_004DD9D0(ColSphere_t* /*querySphere*/, ColTriHit_t* hit, ColSphere_t* sphere)
{
    if (g_QueryResultCount_0070526C == MAX_QUERY_RESULTS) {
        return false;
    }
    if (IsIgnoredMaterial(hit->material)) {
        return true;
    }
    WorldTriangle* triangle = (WorldTriangle*)hit->point;
    ColTriangle_t_Set_004DEA10(&g_SphereWorldTriangle_00706394, triangle->vertices[2], triangle->vertices[1], triangle->vertices[0], &triangle->plane);
    ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
    g_SweepLength_0070637C = NO_HIT_DISTANCE;
    if (!Sphere_HitTriangle_0041F086(sphere, &g_SphereWorldTriangle_00706394, result, &g_SweepLength_0070637C)) {
        return true;
    }

    g_QueryResultCount_0070526C += 1;
    result->hitShape = hit->point;
    result->worldSector = hit->sector;
    result->triangleIndex = ((const WorldTriangle*)hit->point)->index;
    result->queryShapeType = SHAPE_SPHERE;
    result->queryShape = sphere;
    result->hitShapeType = SHAPE_TRIANGLE;
    // For world hits the entity field points to the triangle.
    result->entity = (CEntity*)hit->point;
    result->hitKind = HIT_KIND_WORLD;
    result->distance = g_SweepLength_0070637C;
    Whole(result->normal) = ((const WorldTriangle*)hit->point)->plane;
    result->worldAtomic = hit->world;
    return true;
}

// Fills the list of touched sectors with the loaded ones whose box the sphere reaches.
// Without streaming that is the level's only sector.
// @fn 0x004DDAC0 void(ecx)
extern "C" void ColSphere_t_CollectWorldSectors_004DDAC0(ColSphere_t* self)
{
    if (!BeginSectorCollection()) {
        return;
    }
    StreamedLevelSectorManager* manager = g_SectorManager_00789464;
    for (int32_t i = 0; i < manager->numSlots; i++) {
        StreamedLevelSector* sector = &manager->slots[i];
        if (sector->state != SECTOR_READY) {
            continue;
        }
        ColBox_t box = SectorBox(sector);
        if (Sphere_IntersectsBox_004D67E0(self, &box)) {
            AddTouchedSector(sector);
        }
    }
}

// Collects the triangles the sphere hits when it moves along `sweep`, last triangle first.
// Triangles that face the direction of movement by more than `maxFacing` (a cosine) are left
// out. Appends to `hits` and adds to `hitCount`. Returns whether there were any.
// @fn 0x004DDCC0 eax(ecx,s0,s1,s2,s3,s4,s5)
extern "C" int32_t ColSphere_t_SweepAndSlide_004DDCC0(ColSphere_t* self, const float* maxFacing, int32_t triangleCount, ColTriangle_t** triangles,
                                                      const Vec4* sweep, ColTriangle_t** hits, int32_t* hitCount)
{
    float time = 1.0f;
    bool hitAny = false;
    Vec4 direction = *sweep;
    // The original makes this test twice in a row, probably once in an inlined Normalise.
    if (!IsNearlyZero(direction)) {
        float scale = (float)(1.0 / (double)Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }

    for (int32_t i = triangleCount; i != 0;) {
        i--;
        Vec4 sweepCopy = *sweep;
        float facing = Vec3_Dot_0060D8E0(&triangles[i]->normal, &direction);
        if (*maxFacing < facing) {
            continue;
        }
        if (ColSphere_t_SweepTriangle_004DD8A0(self, &sweepCopy, triangles[i], &time)) {
            hits[*hitCount] = triangles[i];
            *hitCount += 1;
            hitAny = true;
        }
    }
    return hitAny;
}

// Works out how far the sphere moved since its previous position, and its velocity, for the
// triangle tests that follow. Returns the velocity.
// @fn 0x004DDE70 eax(s0)
extern "C" Vec4* ColSphere_t_BeginSweep_004DDE70(ColSphere_t* sphere)
{
    Vec4 centre = Whole(sphere->centre);
    Vec4 movement = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&movement, &centre, &sphere->prevCentre);
    g_SweepLength_0070637C = Vec3_Length_0060DA40(&movement);

    float frameTime = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    if ((float)fabs(frameTime) > 0.0f) {
        Vec3_Scale_0060D860(&velocity, &movement, (float)(1.0 / (double)frameTime));
    }
    g_SweepVelocity_00706384 = velocity;
    return &g_SweepVelocity_00706384;
}

// Tests the sphere against an entity's mesh. The sphere is moved into the entity's space for
// that, and the hit back into the world.
// @fn 0x004DDF90 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColSphere_t_HitEntityMesh_004DDF90(ColSphere_t* self, CEntity* entity, ColMesh_t* mesh, ColResult_t* result, float* distance)
{
    ColSphere_t local = {};
    Frame_t* frame = ((Clump_t*)entity->clump)->rootFrame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    const Matrix* world = &frame->world;
    Matrix toLocal = {};
    toLocal.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toLocal, world, false);

    local.radius = self->radius;
    local.radiusSq = (float)((double)self->radius * self->radius);
    Vec3_Sub_0060D830(&local.centre, &self->centre, world->m[3]);
    Vec3_Sub_0060D830(&local.prevCentre, &self->prevCentre, world->m[3]);
    Vec3_RotateBy_00580390(&Whole(local.centre), &Whole(local.centre), &toLocal);
    Vec3_RotateBy_00580390(&Whole(local.prevCentre), &Whole(local.prevCentre), &toLocal);

    if (!ColMesh_t_HitSphere_004DCD20(mesh, &local, result, distance)) {
        return 0;
    }
    Vec3_TransformBy_00580410(&Whole(result->point), &Whole(result->point), world);
    Vec3_RotateBy_00580390(&Whole(result->normal), &Whole(result->normal), world);
    return 1;
}

// Adds the mesh triangles of the entities near the sphere to the camera's triangle list, as
// far as there is room. An entity without a mesh in the world gets a temporary one, which
// FreeCollisionMeshes releases. Callers pass a second argument that is never read.
// @fn 0x004DE170 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_CollectTriangles_004DE170(ColSphere_t* self, uint32_t skipClasses, word_t /*unused*/)
{
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, self);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (CollisionMask(entity) & skipClasses) {
            continue;
        }
        CColData* colData = (CColData*)entity->collisionObject;
        ColMesh_t* mesh = colData->instance->mesh;
        ColMesh_t* sharedMesh = colData->archetype->mesh;
        if (!Sphere_TestSphere_004D8540(self, colData->instance->boundSphere) || !sharedMesh) {
            continue;
        }
        if (!mesh) {
            mesh = ColMesh_t_Clone_004DD520(sharedMesh);
            ColMesh_t_Transform_004DCF30(mesh, sharedMesh, &((Clump_t*)entity->clump)->rootFrame->local);
            g_CollisionMeshes_0076F32C[g_CollisionMeshCount_0076F328] = mesh;
            g_CollisionMeshCount_0076F328 += 1;
        }
        for (uint32_t i = 0; i < mesh->triangleCount; i++) {
            if (g_CollisionTriangleCount_0076F2D0 >= MAX_COLLISION_TRIANGLES) {
                continue;
            }
            const ColTriangle_t* source = &mesh->triangles[i];
            ColTriangle_t* triangle = &g_CollisionTriangles_0076F2C4[g_CollisionTriangleCount_0076F2D0];
            g_CollisionTriangleCount_0076F2D0 += 1;
            triangle->v0 = source->v0;
            triangle->v1 = source->v1;
            triangle->v2 = source->v2;
            triangle->normal = source->normal;
            triangle->planeD = source->planeD;
            triangle->dominantAxis = source->dominantAxis;
            if (g_CollisionTrianglePeak_0076F2D4 < g_CollisionTriangleCount_0076F2D0) {
                g_CollisionTrianglePeak_0076F2D4 = g_CollisionTriangleCount_0076F2D0;
            }
        }
    }
    FreeEntityList(entities);
    return 1;
}

// ---- Cylinders ----

// Finds the highest point where the cylinder touches the mesh.
// @fn 0x004DEC50 eax(ecx,s0,s1)
extern "C" int32_t ColCylinder_t_HitMesh_004DEC50(ColCylinder_t* self, ColMesh_t* mesh, ColResult_t* result)
{
    float highest = -9999999.0f;
    bool found = false;
    for (uint32_t i = 0; i < mesh->triangleCount; i++) {
        if (Cylinder_HitTriangle_004DA8F0(&mesh->triangles[i], self, &g_CylinderMeshResult_007063C8) &&
            highest < g_CylinderMeshResult_007063C8.point.y) {
            highest = g_CylinderMeshResult_007063C8.point.y;
            result->hitShape = &mesh->triangles[i];
            Whole(result->point) = Whole(g_CylinderMeshResult_007063C8.point);
            result->hitShapeType = SHAPE_TRIANGLE;
            found = true;
        }
    }
    return found;
}

// Fills the list of touched sectors with the loaded ones whose box the cylinder's bounding
// sphere hits. Without streaming that is the level's only sector.
// @fn 0x004DED40 void(ecx)
extern "C" void ColCylinder_t_CollectWorldSectors_004DED40(ColCylinder_t* self)
{
    if (!BeginSectorCollection()) {
        return;
    }
    StreamedLevelSectorManager* manager = g_SectorManager_00789464;
    for (int32_t i = 0; i < manager->numSlots; i++) {
        StreamedLevelSector* sector = &manager->slots[i];
        if (sector->state != SECTOR_READY) {
            continue;
        }
        ColBox_t box = SectorBox(sector);
        ColResult_t result;
        ColResult_t_Constructor_004DEB10(&result);
        float distance = NO_HIT_DISTANCE;
        // The bounding sphere inside the cylinder is laid out like a ColSphere_t.
        if (Sphere_HitBox_004D6BB0((const ColSphere_t*)&self->boundCentre, &box, &result, &distance)) {
            AddTouchedSector(sector);
        }
    }
}

// Constructor: an upright cylinder around `centre`. Its bounding sphere reaches 1 further than
// it has to. Returns self.
// @fn 0x004DEF60 eax(ecx,s0,s1,s2)
extern "C" ColCylinder_t* ColCylinder_t_Set_004DEF60(ColCylinder_t* self, const Vec4* centre, float radius, float height)
{
    CSphere_t* bound = (CSphere_t*)&self->boundCentre;
    Whole(self->centre) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(self->prevCentre) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    *bound = CSphere_t{};
    Whole(self->axis) = Vec4{0.0f, 1.0f, 0.0f, 0.0f};

    Whole(self->centre) = *centre;
    Whole(self->prevCentre) = *centre;
    self->radius = radius;
    self->height = height;
    double radiusSq = (double)radius * radius;
    AT(float, self, 0x34) = (float)radiusSq;

    float reach = (float)sqrt((float)((double)height * height + radiusSq));
    SearchSphere_t sphere;
    SearchSphere_t_Constructor_0043EA00(&sphere, &Whole(self->centre), (float)(reach + 1.0));
    CSphere_t_operatorAssign_004A17C0(bound, (CSphere_t*)&sphere);
    return self;
}
