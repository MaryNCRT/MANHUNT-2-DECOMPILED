// Setting up lines and triangles, the world box of a collision object, the collision step of a
// character, line and box queries against the entities, and the sphere against box, sphere
// against world and point in triangle tests.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float NEARLY_ZERO = 1e-5f;
static const uint32_t MAX_QUERY_RESULTS = 60;

enum {
    CLASS_PED = 7,            // low bits of CEntity::classFlags
    CLASS_PLAYER = 0x20F,
    CLASS_100001 = 0x100001,  // skipped by queries unless g_IncludeClass100001 is set (?)
    ENTITY_MESH_COLLISION = 8,
    SHAPE_SPHERE = 1,
    SHAPE_BOX = 3,
    SHAPE_LINE = 6,
    HIT_KIND_ENTITY = 8,
    HIT_KIND_WORLD = 10,
};

// Bits of CColData::disabled
enum {
    COLLISION_OFF = 1,
    COLLISION_LINES_ONLY = 2,
};

// Values of ColTriangle_t::dominantAxis
enum {
    AXIS_X_POSITIVE = 0,
    AXIS_X_NEGATIVE = 1,
    AXIS_Y_POSITIVE = 2,
    AXIS_Y_NEGATIVE = 3,
    AXIS_Z_POSITIVE = 4,
    AXIS_OTHER = 5,
};

// The triangle a world callback is given. The nearest-hit callbacks leave a pointer to one in
// the entity field of the result.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};
MH2_SIZE(WorldTriangle, 0x20);

// Results of the "all hits" queries: preallocated, and how many are in use.
extern "C" ColResult_t** g_QueryResults_00705268;
extern "C" uint32_t g_QueryResultCount_0070526C;

// World sectors near the shape being tested, filled by the CollectWorldSectors functions.
extern "C" void* g_CollectedSectors_00705270[];
extern "C" int32_t g_CollectedSectorCount_00706370;
extern "C" int32_t g_UnloadedWorldResult_00704FF8;  // what a query answers outside the loaded world

// Settings of the running entity query, read by EntityPassesQueryFilter.
extern "C" uint32_t g_QueryMask_00704FE8;
extern "C" int32_t g_TestMeshEntities_0069708C;
extern "C" int32_t g_TestShapeEntities_00697090;
extern "C" int32_t g_IncludeClass100001_00704F64;

extern "C" float g_ClosestDistance_00697084;        // line queries
extern "C" float g_ClosestCylinderDistance_00697098;  // sphere queries
extern "C" ColTriangle_t g_SphereHitTriangle_007050C0;
extern "C" Vec4 g_SweepVelocity_00706384;  // set by ColSphere_t_BeginSweep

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
// @abi 0x00414C60 eax(ecx,s0)
extern "C" void* Vec3ScaleAssign_00414C60(void* self, float scale);
// @abi 0x00415CA0 eax(s0,s1,s2)
extern "C" void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
extern "C" void* VectorAdd_004308D0(void* out, const void* a, const void* b);
// @abi 0x0057DE70 al(s0,s1,s2)
extern "C" bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
// @abi 0x0060D950 void(s0,s1,s2,s3)
extern "C" void Vec3_TransformPointArray_0060D950(Vec4* out, const Vec4* in, int32_t count, const Matrix* matrix);

// @abi 0x00586790 eax(s0)
extern "C" int32_t IsPointInLoadedSector_00586790(const Vec3* point);
// @abi 0x005867C0 eax(s0,s1)
extern "C" Vec4* GetNearestNodePosition_005867C0(Vec4* result, const Vec4* position);
typedef bool (*SphereTriangleCallback)(ColSphere_t* sphere, ColTriHit_t* hit, void* userData);
// @abi 0x0060EBE0 al(s0,s1,s2,s3,s4)
extern "C" bool Sphere_ForAllWorldTriangles_0060EBE0(void* world, void* sector, ColSphere_t* sphere, SphereTriangleCallback callback, void* userData);
// Only its address is used here.
extern "C" bool SphereWorldCb_Closest_004D76B0(ColSphere_t* sphere, ColTriHit_t* hit, ColResult_t* result);

// @abi 0x00414CD0 void(ecx)
extern "C" void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D4820 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitSphereListClosest_004D4820(ColLine_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance);
// @abi 0x004D4B00 eax(ecx)
extern "C" int32_t ColLine_t_IsWorldLoadedHere_004D4B00(ColLine_t* self);
// @abi 0x004D4C90 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_HitMeshClosest_004D4C90(ColLine_t* self, ColMesh_t* mesh, ColResult_t* result, float* distance, const Matrix* matrix);
// @abi 0x004D5BC0 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_FindWorldHit_004D5BC0(ColLine_t* self, ColResult_t* result, float* distance);
// @abi 0x004D7D00 eax(s0,s1)
extern "C" int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
// @abi 0x004D7E60 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitBox_004D7E60(ColLine_t* line, ColBox_t* box, ColResult_t* result, float* distance);
// @abi 0x004D88E0 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x004DB020 eax(ecx,s0)
extern "C" ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x004DB640 eax(ecx,s0)
extern "C" ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DDAC0 void(ecx)
extern "C" void ColSphere_t_CollectWorldSectors_004DDAC0(ColSphere_t* self);
// @abi 0x004DE980 void(ecx)
extern "C" void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self);
// @abi 0x004DEA10 void(ecx,s0,s1,s2,s3)
extern "C" void ColTriangle_t_Set_004DEA10(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2, const Vec4* plane);
// @abi 0x004DEA80 void(ecx)
extern "C" void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self);
// @abi 0x004DD7B0 void()
extern "C" void ClearQueryResults_004DD7B0();

// @abi 0x004D0E50 void()
extern "C" void SortContacts_004D0E50();
// @abi 0x004D0E60 void()
extern "C" void ClearContacts_004D0E60();
// @abi 0x004D1030 void()
extern "C" void PopIgnoreEntity_004D1030();
// @abi 0x004D1040 void(s0)
extern "C" void MarkIgnoreEntity_004D1040(CEntity* entity);
// @abi 0x004DAE00 void(s0)
extern "C" void AddLineContact_004DAE00(const Vec4* point);
// @abi 0x007D8D50 eax(ecx)
extern "C" int32_t CColData_TransformSpheres_007D8D50(CColData* self);
// @abi 0x004D24B0 eax(ecx)
extern "C" int32_t CCharColData_CollideLines_004D24B0(CCharColData* self);
// @abi 0x004D26E0 eax(ecx)
extern "C" int32_t CCharColData_CollideUnlockedEntities_004D26E0(CCharColData* self);
// @abi 0x004D2790 eax(ecx)
extern "C" int32_t CCharColData_CollideSpheres_004D2790(CCharColData* self);
// @abi 0x004D2860 eax(ecx)
extern "C" int32_t CCharColData_CollideNearPeds_004D2860(CCharColData* self);
// @abi 0x004D29C0 eax(ecx)
extern "C" int32_t CCharColData_CheckStandingRoom_004D29C0(CCharColData* self);

// @abi 0x004E8720 void(ecx,s0)
extern "C" void EntityList_t_CollectAlongLine_004E8720(EntityList_t* self, const ColLine_t* line);
// @abi 0x007D8970 eax(ecx)
extern "C" CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
extern "C" CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x004D47B0 eax(s0)
extern "C" int32_t EntityPassesQueryFilter_004D47B0(CEntity* entity);
// @abi 0x00427261 eax(ecx)
extern "C" int32_t CPedBodyAnim_t_IsFallenOrDying_00427261(void* self);
// @abi 0x004A1860 eax(ecx,s0)
extern "C" void* CopyStruct28_004A1860(void* self, const void* other);

// Defined further down.
extern "C" int32_t Sphere_HitBox_004D6BB0(const ColSphere_t* sphere, const ColBox_t* box, ColResult_t* result, float* distance);

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline ColArchetype_t* WorldShapes(CEntity* entity)
{
    return ((CColData*)entity->collisionObject)->instance;
}

static inline Frame_t* RootFrame(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame;
}

// ---- Lines and triangles ----

// @fn 0x00414D40 void(ecx,s0,s1)
extern "C" void ColLine_t_Set_00414D40(ColLine_t* self, const Vec4* start, const Vec4* end)
{
    Whole(self->Start) = *start;
    Whole(self->End) = *end;
    ColLine_t_UpdateDirection_00414CD0(self);
}

// @fn 0x00415CF0 eax(ecx,s0,s1)
extern "C" ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end)
{
    Whole(self->Delta) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(self->Direction) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(self->Start) = *start;
    Whole(self->End) = *end;
    ColLine_t_UpdateDirection_00414CD0(self);
    return self;
}

// @fn 0x0042DFF0 void(ecx,s0)
extern "C" void ColLine_t_SetStart_0042DFF0(ColLine_t* self, const Vec4* start)
{
    Whole(self->Start) = *start;
    ColLine_t_UpdateDirection_00414CD0(self);
}

// @fn 0x0042E020 void(ecx,s0)
extern "C" void ColLine_t_SetEnd_0042E020(ColLine_t* self, const Vec4* end)
{
    Whole(self->End) = *end;
    ColLine_t_UpdateDirection_00414CD0(self);
}

// Constructor from three corners: works out the normal, the plane and the main axis.
// @fn 0x004A8F50 eax(ecx,s0,s1,s2)
extern "C" ColTriangle_t* ColTriangle_t_SetVertices_004A8F50(ColTriangle_t* self, Vec3* v0, Vec3* v1, Vec3* v2)
{
    self->planeD = 0.0f;
    self->normal = Vec3{0.0f, 0.0f, 0.0f};
    self->v1 = v1;
    self->v0 = v0;
    self->v2 = v2;
    ColTriangle_t_ComputeNormal_004DEA80(self);
    self->planeD = Vec3_Dot_0060D8E0(&self->normal, self->v0);
    ColTriangle_t_ComputeDominantAxis_004DE980(self);
    return self;
}

// ---- Box against the entities ----

// Adds a hit of the box on an entity to the query results. `hitShape` is already stored.
static inline void FinishBoxHit(int32_t hitShapeType, float distance, CEntity* entity)
{
    ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
    result->hitShapeType = hitShapeType;
    result->distance = distance;
    result->entity = entity;
    result->hitKind = HIT_KIND_ENTITY;
    g_QueryResultCount_0070526C += 1;
}

static inline void StartBoxHit(ColBox_t* box)
{
    ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
    result->queryShape = box;
    result->queryShapeType = SHAPE_BOX;
}

// Tests the lines, then the spheres of an entity, and adds the first that touches the box to
// the query results. Unlike the bounds test this does not check that the results have room.
static inline void AddFirstShapeHit(ColBox_t* box, CEntity* entity)
{
    float distance = NO_HIT_DISTANCE;
    ColLineList_t* lines = WorldShapes(entity)->lines;
    ColSphereList_t* spheres = WorldShapes(entity)->spheres;
    for (uint32_t i = 0; i < lines->count; i++) {
        ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        if (Line_HitBox_004D7E60(ColLineList_t_GetLine_004DB020(lines, i), box, result, &distance)) {
            StartBoxHit(box);
            ColLine_t* line = ColLineList_t_GetLine_004DB020(lines, i);
            g_QueryResults_00705268[g_QueryResultCount_0070526C]->hitShape = line;
            FinishBoxHit(SHAPE_LINE, distance, entity);
            return;
        }
    }
    for (uint32_t i = 0; i < spheres->count; i++) {
        ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        if (Sphere_HitBox_004D6BB0(ColSphereList_t_GetSphere_004DB640(spheres, i), box, result, &distance)) {
            StartBoxHit(box);
            ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(spheres, i);
            g_QueryResults_00705268[g_QueryResultCount_0070526C]->hitShape = sphere;
            FinishBoxHit(SHAPE_SPHERE, distance, entity);
            return;
        }
    }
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

// Fills the query results with the entities that touch the box, except those whose collision
// mask has a bit of `skipMask`. With `boundsOnly` the bounding sphere decides.
// The entities are gathered with the box passed as if it were a line; both start with two points.
// @fn 0x004D05E0 eax(ecx,s0,s1)
extern "C" int32_t ColBox_t_FindEntityHits_004D05E0(ColBox_t* self, uint32_t skipMask, int32_t boundsOnly)
{
    ClearQueryResults_004DD7B0();
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectAlongLine_004E8720(&entities, (const ColLine_t*)self);

    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (((CTypeData*)entity->typeData)->collisionMask & skipMask) {
            continue;
        }
        if (!g_IncludeClass100001_00704F64 && entity->classFlags == CLASS_100001) {
            continue;
        }
        float distance = NO_HIT_DISTANCE;
        ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        if (!Sphere_HitBox_004D6BB0(WorldShapes(entity)->boundSphere, self, result, &distance)) {
            continue;
        }
        if (!boundsOnly) {
            AddFirstShapeHit(self, entity);
        } else if (g_QueryResultCount_0070526C < MAX_QUERY_RESULTS) {
            StartBoxHit(self);
            g_QueryResults_00705268[g_QueryResultCount_0070526C]->hitShape = WorldShapes(entity)->boundSphere;
            FinishBoxHit(SHAPE_SPHERE, distance, entity);
        }
    }

    int32_t hit = g_QueryResultCount_0070526C != 0;
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
    return hit;
}

// ---- Collision objects ----

// Sets the world box to the bounds of the eight moved corners of the local box. Returns
// whether the object has a box.
// @fn 0x004D11F0 eax(ecx)
extern "C" int32_t CColData_UpdateWorldBox_004D11F0(CColData* self)
{
    ColBox_t* worldBox = self->instance->box;
    if (!worldBox) {
        return 0;
    }
    const Vec3& low = self->archetype->box->min;
    const Vec3& high = self->archetype->box->max;
    Vec4 corners[8] = {
        {low.x, low.y, low.z, 0.0f},
        {high.x, low.y, low.z, 0.0f},
        {low.x, high.y, low.z, 0.0f},
        {high.x, high.y, low.z, 0.0f},
        {low.x, low.y, high.z, 0.0f},
        {high.x, low.y, high.z, 0.0f},
        {low.x, high.y, high.z, 0.0f},
        {high.x, high.y, high.z, 0.0f},
    };
    Vec4 moved[8] = {};
    Vec3_TransformPointArray_0060D950(moved, corners, 8, self->matrix);

    Vec4 min = {NO_HIT_DISTANCE, NO_HIT_DISTANCE, NO_HIT_DISTANCE, 0.0f};
    Vec4 max = {-NO_HIT_DISTANCE, -NO_HIT_DISTANCE, -NO_HIT_DISTANCE, 0.0f};
    for (const Vec4& corner : moved) {
        if (min.x > corner.x) {
            min.x = corner.x;
        }
        if (min.y > corner.y) {
            min.y = corner.y;
        }
        if (min.z > corner.z) {
            min.z = corner.z;
        }
        if (max.x < corner.x) {
            max.x = corner.x;
        }
        if (max.y < corner.y) {
            max.y = corner.y;
        }
        if (max.z < corner.z) {
            max.z = corner.z;
        }
    }
    Whole(worldBox->min) = min;
    Whole(worldBox->max) = max;
    return 1;
}

static inline bool IsPlayer(const CCharColData* self)
{
    return (((CEntity*)self->owner)->classFlags & CLASS_PLAYER) == CLASS_PLAYER;
}

// Moves the spheres to where the matrix puts them now, even if that was done before.
static inline void RefreshSpheres(CCharColData* self)
{
    self->instance->spheres->transformed = 0;
    CColData_TransformSpheres_007D8D50(self);
}

static inline int32_t CollideSpheresIgnoring(CCharColData* self, CEntity* ignored)
{
    MarkIgnoreEntity_004D1040(ignored);
    int32_t hit = CCharColData_CollideSpheres_004D2790(self);
    PopIgnoreEntity_004D1030();
    return hit;
}

// The sphere part of the collision step. A player that moved more than 0.4 is first tried half
// way along the movement, at the present height, so that it does not pass through things.
static inline int32_t CollideMovedSpheres(CCharColData* self, CEntity* ignored)
{
    const ColSphere_t* previous = ColSphereList_t_GetSphere_004DB640(self->instance->spheres, 0);
    const ColSphere_t* current = ColSphereList_t_GetSphere_004DB640(self->instance->spheres, 0);
    Vec4 movement;
    Vec3Sub_00415CA0(&movement, &current->centre, &previous->prevCentre);
    float distance = Vec3_Length_0060DA40(&movement);

    if (distance == 0.0f) {
        MarkIgnoreEntity_004D1040(ignored);
        int32_t hit = CCharColData_CollideUnlockedEntities_004D26E0(self);
        PopIgnoreEntity_004D1030();
        return hit;
    }
    if (IsPlayer(self) && distance > 0.4f) {
        Vec3ScaleAssign_00414C60(&movement, 0.5f);
        const ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self->instance->spheres, 0);
        Vec4 halfWay;
        VectorAdd_004308D0(&halfWay, &sphere->prevCentre, &movement);

        Vec4 savedPosition = *(Vec4*)self->matrix->m[3];
        *(Vec4*)self->matrix->m[3] = halfWay;
        self->matrix->m[3][1] = savedPosition.y;
        RefreshSpheres(self);
        int32_t hit = CollideSpheresIgnoring(self, ignored);
        *(Vec4*)self->matrix->m[3] = savedPosition;
        if (hit) {
            return hit;  // the spheres stay half way
        }
        RefreshSpheres(self);
    }
    return CollideSpheresIgnoring(self, ignored);
}

// Collision step of a character: gathers its contacts with the world and the entities, `ignored`
// left out, and returns whether there are any. With `linesOnly` only the line to the ground is
// tested. Outside the loaded world everyone but the player just stands on the nearest node.
// @fn 0x004D2C00 eax(ecx,s0,s1:b)
extern "C" int32_t CCharColData_Collide_004D2C00(CCharColData* self, CEntity* ignored, bool linesOnly)
{
    bool testLines = linesOnly;
    bool testSpheres = !linesOnly;
    bool testStandingRoom = !linesOnly;
    bool testPeds = !linesOnly;
    int32_t lineHit = 0;
    int32_t sphereHit = 0;
    int32_t standingHit = 0;
    int32_t pedHit = 0;

    ClearContacts_004D0E60();
    if (self->disabled & COLLISION_OFF) {
        return 0;
    }
    if (!self->instance->lines) {
        return 0;
    }

    Vec4 position = Whole(ColLineList_t_GetLine_004DB020(self->instance->lines, 0)->Start);
    if (!IsPointInLoadedSector_00586790((const Vec3*)&position) && ((CEntity*)self->owner)->classFlags != CLASS_PLAYER) {
        testLines = false;
        testStandingRoom = false;
        testPeds = false;
    }

    if (testLines) {
        MarkIgnoreEntity_004D1040(ignored);
        lineHit = CCharColData_CollideLines_004D24B0(self);
        if (self->disabled & COLLISION_LINES_ONLY) {
            SortContacts_004D0E50();
            PopIgnoreEntity_004D1030();
            return lineHit;
        }
        PopIgnoreEntity_004D1030();
    } else if (linesOnly) {
        Vec4 ground;
        GetNearestNodePosition_005867C0(&ground, &position);
        ground.y = (float)(ground.y - 1.0);
        lineHit = !Vec4NearlyEqual_0057DE70(&position, &ground, NEARLY_ZERO);
        AddLineContact_004DAE00(&ground);
        if (self->disabled & COLLISION_LINES_ONLY) {
            return lineHit;
        }
    }

    if (testSpheres) {
        sphereHit = CollideMovedSpheres(self, ignored);
    }
    if (testStandingRoom && IsPlayer(self)) {
        MarkIgnoreEntity_004D1040(ignored);
        standingHit = CCharColData_CheckStandingRoom_004D29C0(self);
        PopIgnoreEntity_004D1030();
    }
    if (testPeds) {
        MarkIgnoreEntity_004D1040(ignored);
        pedHit = CCharColData_CollideNearPeds_004D2860(self);
        PopIgnoreEntity_004D1030();
    }
    SortContacts_004D0E50();
    return lineHit || sphereHit || pedHit || standingHit;
}

// ---- Lines against the entities ----

// Nearest hit of the line on one entity: on its mesh if it has one, else on its spheres, else
// on its bounding sphere. `distance` is the squared limit and is updated.
// @fn 0x004D4E80 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitEntityClosest_004D4E80(ColLine_t* self, CEntity* entity, ColResult_t* result, float* distance)
{
    ColArchetype_t* shapes = WorldShapes(entity);
    ColMesh_t* localMesh = ((CColData*)entity->collisionObject)->archetype->mesh;
    ColSphereList_t* spheres = shapes->spheres;

    if (!localMesh && !spheres) {
        if (!Line_HitSphere_004D88E0(self, shapes->boundSphere, result, distance)) {
            return 0;
        }
        result->hitShape = WorldShapes(entity)->boundSphere;
        result->hitShapeType = SHAPE_SPHERE;
    } else {
        if (!Line_TestSphere_004D7D00(self, shapes->boundSphere)) {
            return 0;
        }
        int32_t hit;
        if (!localMesh) {
            hit = ColLine_t_HitSphereListClosest_004D4820(self, spheres, result, distance);
        } else if ((entity->flags & ENTITY_MESH_COLLISION) && WorldShapes(entity)->mesh) {
            hit = ColLine_t_HitMeshClosest_004D4C90(self, WorldShapes(entity)->mesh, result, distance, nullptr);
        } else {
            const Matrix* matrix = &RootFrame(entity)->local;
            hit = ColLine_t_HitMeshClosest_004D4C90(self, ((CColData*)entity->collisionObject)->archetype->mesh, result, distance, matrix);
        }
        if (!hit) {
            return 0;
        }
    }

    result->queryShape = self;
    result->queryShapeType = SHAPE_LINE;
    result->entity = entity;
    result->hitKind = HIT_KIND_ENTITY;
    result->noResponse = (entity->flags & ENTITY_MESH_COLLISION) != 0;
    result->distance = *distance;
    return 1;
}

// Adds every hit of the line on the entities to the query results. With `boundsOnly` only the
// bounding spheres are tested; without it nothing checks that the results have room.
// Returns whether the list has any result, earlier ones included.
// @fn 0x004D5C20 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_HitEntitiesAll_004D5C20(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes, int32_t boundsOnly)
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
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (!EntityPassesQueryFilter_004D47B0(entity)) {
            continue;
        }
        float distance = g_ClosestDistance_00697084;
        if (!boundsOnly) {
            if (ColLine_t_HitEntityClosest_004D4E80(self, entity, g_QueryResults_00705268[g_QueryResultCount_0070526C], &distance)) {
                g_QueryResultCount_0070526C += 1;
            }
            continue;
        }

        // A ped that has fallen is tested around its model's position instead of its usual bounds.
        ColSphere_t moved;
        ColSphere_t* sphere;
        if ((entity->classFlags & CLASS_PED) == CLASS_PED &&
            CPedBodyAnim_t_IsFallenOrDying_00427261(((CPed*)entity)->m_pBodyAnim)) {
            CopyStruct28_004A1860(&moved, WorldShapes(entity)->boundSphere);
            Whole(moved.centre) = *(const Vec4*)RootFrame(entity)->local.m[3];
            sphere = &moved;
        } else {
            sphere = WorldShapes(entity)->boundSphere;
        }
        if (!Line_HitSphere_004D88E0(self, sphere, g_QueryResults_00705268[g_QueryResultCount_0070526C], &distance)) {
            continue;
        }
        if (g_QueryResultCount_0070526C < MAX_QUERY_RESULTS) {
            ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
            result->queryShape = self;
            result->queryShapeType = SHAPE_LINE;
            result->hitShape = WorldShapes(entity)->boundSphere;
            result->hitShapeType = SHAPE_SPHERE;
            result->distance = distance;
            result->entity = entity;
            result->hitKind = HIT_KIND_ENTITY;
            g_QueryResultCount_0070526C += 1;
        }
    }

    int32_t hit = g_QueryResultCount_0070526C != 0;
    if (entities.begin) {
        Mem_Free_00580EF0(entities.begin);
    }
    return hit;
}

// ---- Points, spheres and triangles ----

// On which side of the edge a..b the point lies, in the plane of the axes U and V.
template <float Vec3::*U, float Vec3::*V>
static inline double EdgeSide(const Vec3* point, const Vec3* a, const Vec3* b)
{
    return ((double)(point->*U) - a->*U) * ((double)(b->*V) - a->*V) - ((double)(b->*U) - a->*U) * ((double)(point->*V) - a->*V);
}

// Is a point of the triangle's plane inside the triangle? Tests in two dimensions, leaving out
// the axis the normal follows most.
// @fn 0x004D69C0 eax(s0,s1)
extern "C" int32_t Triangle_ContainsPoint_004D69C0(const Vec3* point, const ColTriangle_t* triangle)
{
    const Vec3* v0 = triangle->v0;
    const Vec3* v1 = triangle->v1;
    const Vec3* v2 = triangle->v2;
    bool side0;
    bool side1;
    bool side2;
    switch (triangle->dominantAxis) {
    case AXIS_X_POSITIVE:
    case AXIS_X_NEGATIVE:
        side0 = EdgeSide<&Vec3::y, &Vec3::z>(point, v0, v1) >= 0.0;
        side1 = EdgeSide<&Vec3::y, &Vec3::z>(point, v1, v2) >= 0.0;
        side2 = EdgeSide<&Vec3::y, &Vec3::z>(point, v2, v0) >= 0.0;
        break;
    case AXIS_Y_POSITIVE:
    case AXIS_Y_NEGATIVE:
        side0 = EdgeSide<&Vec3::x, &Vec3::z>(point, v0, v1) <= 0.0;
        side1 = EdgeSide<&Vec3::x, &Vec3::z>(point, v1, v2) <= 0.0;
        side2 = EdgeSide<&Vec3::x, &Vec3::z>(point, v2, v0) <= 0.0;
        break;
    case AXIS_Z_POSITIVE:
    case AXIS_OTHER:
        side0 = EdgeSide<&Vec3::x, &Vec3::y>(point, v0, v1) >= 0.0;
        side1 = EdgeSide<&Vec3::x, &Vec3::y>(point, v1, v2) >= 0.0;
        side2 = EdgeSide<&Vec3::x, &Vec3::y>(point, v2, v0) >= 0.0;
        break;
    default:
        // Never happens. The original compares three uninitialised flags here.
        return 0;
    }
    return side0 == side1 && side0 == side2;
}

// Does the sphere touch the box, nearer than `*distance` (squared, updated)? Fills in the
// point and the normal of the result.
// Two oddities of the original: a centre outside the box along all three axes counts as a hit
// but leaves point and normal as they were, and one outside along a single axis gets a point
// on the far side of the centre, because the outward normal is added where it should be
// subtracted.
// @fn 0x004D6BB0 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitBox_004D6BB0(const ColSphere_t* sphere, const ColBox_t* box, ColResult_t* result, float* distance)
{
    const Vec3& centre = sphere->centre;
    Vec4 nearest = {0.0f, 0.0f, 0.0f, 0.0f};  // NO_HIT_DISTANCE along an axis: within the box there
    Vec4 normal = {0.0f, 0.0f, 0.0f, 0.0f};
    float distanceSq = 0.0f;
    int32_t axesInside = 0;

    if (box->min.x > centre.x) {
        float gap = centre.x - box->min.x;
        gap = gap * gap;
        distanceSq = gap;
        nearest.x = box->min.x;
        normal = Vec4{-1.0f, 0.0f, 0.0f, 0.0f};
    } else if (box->max.x < centre.x) {
        float gap = centre.x - box->max.x;
        gap = gap * gap;
        distanceSq = gap;
        nearest.x = box->max.x;
        normal = Vec4{1.0f, 0.0f, 0.0f, 0.0f};
    } else {
        nearest.x = NO_HIT_DISTANCE;
        axesInside = 1;
    }

    if (box->min.y > centre.y) {
        float gap = centre.y - box->min.y;
        gap = gap * gap;
        distanceSq = gap + distanceSq;
        nearest.y = box->min.y;
        Vec4 down = {0.0f, -1.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&normal, &normal, &down);
    } else if (box->max.y < centre.y) {
        float gap = centre.y - box->max.y;
        gap = gap * gap;
        distanceSq = gap + distanceSq;
        nearest.y = box->max.y;
        Vec4 up = {0.0f, 1.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&normal, &normal, &up);
    } else {
        nearest.y = NO_HIT_DISTANCE;
        axesInside += 1;
    }

    if (box->min.z > centre.z) {
        float gap = centre.z - box->min.z;
        gap = gap * gap;
        distanceSq = gap + distanceSq;
        nearest.z = box->min.z;
        Vec4 back = {0.0f, 0.0f, -1.0f, 0.0f};
        Vec3_Add_0060D800(&normal, &normal, &back);
    } else if (box->max.z < centre.z) {
        float gap = centre.z - box->max.z;
        gap = gap * gap;
        distanceSq = gap + distanceSq;
        nearest.z = box->max.z;
        Vec4 front = {0.0f, 0.0f, 1.0f, 0.0f};
        Vec3_Add_0060D800(&normal, &normal, &front);
    } else {
        nearest.z = NO_HIT_DISTANCE;
        axesInside += 1;
    }

    float radiusSq = sphere->radius * sphere->radius;
    if (!(radiusSq > distanceSq) || !(*distance > distanceSq)) {
        return 0;
    }
    *distance = distanceSq;

    switch (axesInside) {
    case 3:  // the centre is in the box
        Whole(result->point) = nearest;
        if (distanceSq == 0.0f) {
            Whole(result->normal) = Vec4{0.0f, 1.0f, 0.0f, 0.0f};
        } else {
            Vec3_Sub_0060D830(&result->normal, sphere, &nearest);
            Vec3Normalise_0041A840(&result->normal);
        }
        break;
    case 2: {  // next to a face
        Whole(result->normal) = normal;
        float gap = (float)sqrt(distanceSq);
        Vec3_Scale_0060D860(&result->point, &normal, gap);
        Vec3_Add_0060D800(&result->point, &result->point, sphere);
        break;
    }
    case 1:  // next to an edge
        if (nearest.x == NO_HIT_DISTANCE) {
            nearest.x = centre.x;
        } else if (nearest.y == NO_HIT_DISTANCE) {
            nearest.y = centre.y;
        } else if (nearest.z == NO_HIT_DISTANCE) {
            nearest.z = centre.z;
        }
        Whole(result->point) = nearest;
        Vec3_Sub_0060D830(&result->normal, sphere, &nearest);
        Vec3Normalise_0041A840(&result->normal);
        break;
    }
    return 1;
}

// Runs the nearest-hit callback over the world triangles near the sphere. The callback leaves
// the triangle it kept in the entity field of the result.
static inline void FindClosestTriangle(ColSphere_t* sphere, ColResult_t* result)
{
    ColSphere_t_CollectWorldSectors_004DDAC0(sphere);
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        void* sector = g_CollectedSectors_00705270[i];
        void* world = AT(void*, sector, 0x1C);
        Sphere_ForAllWorldTriangles_0060EBE0(world, sector, sphere, (SphereTriangleCallback)SphereWorldCb_Closest_004D76B0, result);
    }
}

static inline void SetSphereHitTriangle(const WorldTriangle* triangle)
{
    ColTriangle_t_Set_004DEA10(&g_SphereHitTriangle_007050C0, triangle->vertices[2], triangle->vertices[1], triangle->vertices[0], &triangle->plane);
}

// Sphere_HitWorld for a sphere that moved further than its radius. Follows the movement of the
// centre with a line. Where that hits the world, the sphere is put against the hit for a moment
// to find the triangle it touches; otherwise it is tested where it is.
// @fn 0x004D7790 eax(s0,s1,s2)
extern "C" int32_t Sphere_FinishWorldHit_004D7790(ColSphere_t* sphere, ColResult_t* result, float* distance)
{
    if (Vec3_LengthSquared_0060DA30(&g_SweepVelocity_00706384) == 0.0f) {
        return 0;
    }

    // The unit direction of the movement, which nothing uses.
    Vec4 direction = g_SweepVelocity_00706384;
    if (!((float)fabs(direction.x) <= NEARLY_ZERO && (float)fabs(direction.y) <= NEARLY_ZERO && (float)fabs(direction.z) <= NEARLY_ZERO)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, inverseLength);
    }

    ColLine_t path;
    ColLine_t_ColLine_t_00415CF0(&path, &Whole(sphere->prevCentre), &Whole(sphere->centre));
    g_ClosestCylinderDistance_00697098 = *distance;
    if (!ColLine_t_FindWorldHit_004D5BC0(&path, result, distance)) {
        FindClosestTriangle(sphere, result);
        const WorldTriangle* triangle = (const WorldTriangle*)result->entity;
        if (triangle) {
            SetSphereHitTriangle(triangle);
            result->hitShape = &g_SphereHitTriangle_007050C0;
            *distance = g_ClosestCylinderDistance_00697098;
        }
        return result->hitShape != nullptr;
    }

    // From the centre back to the hit
    Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
    result->queryShape = sphere;
    result->queryShapeType = SHAPE_SPHERE;
    Vec3_Sub_0060D830(&back, &result->point, &sphere->centre);
    float pushLength = Vec3_Length_0060DA40(&back);
    if (Vec3IsZero_0041A300((const Vec3*)&back)) {
        back = Whole(result->normal);
    } else {
        Vec3Normalise_0041A840((Vec3*)&back);
    }

    // The point of the sphere that is furthest along
    Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&reach, &back, sphere->radius);
    Vec4 tip = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&tip, &sphere->centre, &reach);

    Vec4 oldCentre = Whole(sphere->centre);
    Vec4 pathHit = Whole(result->point);
    pushLength = (float)((double)sphere->radius * 0.9f + pushLength);
    Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&push, &back, pushLength);
    Vec4 newCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&newCentre, &sphere->centre, &push);
    Whole(sphere->centre) = newCentre;

    FindClosestTriangle(sphere, result);
    if (!result->hitShape) {
        return 0;  // the sphere stays where it was put
    }
    const WorldTriangle* triangle = (const WorldTriangle*)result->entity;
    SetSphereHitTriangle(triangle);
    Whole(result->point) = tip;
    result->triangleIndex = triangle->index;
    result->hitShape = &g_SphereHitTriangle_007050C0;
    result->hitKind = HIT_KIND_WORLD;
    Whole(sphere->centre) = oldCentre;

    // Negative: the further past the hit, the nearer it counts.
    Vec3_Sub_0060D830(&oldCentre, &oldCentre, &pathHit);
    float depth = -Vec3_LengthSquared_0060DA30(&oldCentre);
    if (*distance > depth) {
        *distance = depth;
    }
    return 1;
}
