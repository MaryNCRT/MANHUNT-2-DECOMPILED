// A sphere against the entities around it, and the obstacle probe of a ped: a copy of the ped's
// shapes that is thrown forward to find what the ped could climb, and the start of that climb.
//
// Distances in results are mostly squared. "Skipped classes" are bits of
// CTypeData::collisionMask that make a query pass over an entity.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BspTriangleCheck_t.h"
#include "mh2/classes/CCharacterPhysTypeData.h"
#include "mh2/classes/CCharacterPhysics.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedBodyAnim_t.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriQuery_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/EntityList_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/WorldSector_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float NEARLY_ZERO = 1e-5f;
static const uint32_t MAX_QUERY_RESULTS = 60;
static const uint32_t PROBE_SKIPPED_CLASSES = 0x8007210;
static const int32_t NUM_START_LINES = 7;

enum {
    ENTITY_MESH_COLLISION = 8,  // CEntity::flags
    SHAPE_SPHERE = 1,
    HIT_KIND_ENTITY = 8,
};

// CEntity::classFlags of the entities that queries normally pass over
static const uint32_t CLASS_100001 = 0x100001;

// What the probe found (CObstacleProbe_t+D0). The names are read off the animations they start.
enum {
    PROBE_NOTHING = 0,
    PROBE_REJECTED = 1,
    PROBE_NO_ROOM = 2,  // (?) the result is negative: nothing above or beyond the start
    PROBE_CLIMB_ON = 3,
    PROBE_CLIMB_OVER = 4,
    PROBE_CLIMB_ON_HIGH = 5,
    PROBE_CLIMB_OVER_HIGH = 6,
};

// Body states; the names are the game's own BT_ strings.
enum {
    BT_JUMP_CLIMBOVER = 0x4C,
    BT_JUMP_CLIMBON = 0x4D,
    BT_JUMP_CLIMBOVERFROMCOVER = 0x4E,
};

enum { PED_STATE_CLIMBING = 0x14 };

extern "C" {
extern ColResult_t** g_SphereContacts_00705140;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern int32_t g_IncludeClass100001_00704F64;
extern float g_ProbeSphereRadius_0069C3C0;
extern ColLine_t g_Lines_006DDDF0[];  // nothing but the constructor uses them
extern BspTriangleCheck_t g_BspTriangleCheck_0078B2B8;

// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x007CFF20 void(ecx)
void VectorFree_007CFF20(void* self);

// Vectors and matrices
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* a);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x00430900 eax(s0,s1,s2)
void* VectorScale_00430900(void* out, const void* a, float scale);
// @abi 0x00415CA0 eax(s0,s1,s2)
void* Vec3Sub_00415CA0(void* out, const void* a, const void* b);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// @abi 0x00580050 st0(ecx,s0:4)
float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);
// @abi 0x005C0880 void(ecx)
void Frame_t_UpdateIfDirty_005C0880(Frame_t* self);

// Collision
// @abi 0x004DD7B0 void()
void ClearQueryResults_004DD7B0();
// @abi 0x004DB490 void()
void ClearSphereContacts_004DB490();
// @abi 0x004E7C00 void(ecx,s0)
void EntityList_t_CollectInSphere_004E7C00(EntityList_t* self, const ColSphere_t* sphere);
// @abi 0x007D8970 eax(ecx)
CEntity* EntityList_t_First_007D8970(EntityList_t* self);
// @abi 0x007D8A30 eax(ecx)
CEntity* EntityList_t_Next_007D8A30(EntityList_t* self);
// @abi 0x004D85C0 eax(s0,s1,s2,s3)
int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance);
// @abi 0x004DA1E0 al(s0,s1,s2)
bool Sphere_TestTriangle_004DA1E0(const ColTriangle_t* triangle, const ColSphere_t* sphere, Vec4* closest);
// @abi 0x004DD8C0 eax(ecx,s0,s1,s2)
int32_t ColSphere_t_HitLineList_004DD8C0(ColSphere_t* self, ColLineList_t* lines, ColResult_t* result, float* distance);
// @abi 0x004DD940 eax(ecx,s0,s1,s2)
int32_t ColSphere_t_HitSphereList_004DD940(ColSphere_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance);
// @abi 0x004DCD20 eax(ecx,s0,s1,s2)
int32_t ColMesh_t_HitSphere_004DCD20(ColMesh_t* self, ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x004DDF90 eax(ecx,s0,s1,s2,s3)
int32_t ColSphere_t_HitEntityMesh_004DDF90(ColSphere_t* self, CEntity* entity, ColMesh_t* mesh, ColResult_t* result, float* distance);
// @abi 0x004DCB40 eax(ecx,s0,s1)
int32_t ColSphereList_t_Collide_004DCB40(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds);
// @abi 0x004D1FE0 eax(ecx)
int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self);
// @abi 0x004D0EF0 void(ecx)
void CColData_IgnoreNonPedEntities_004D0EF0(CColData* self);
// @abi 0x005CFCD0 al(ecx,s0,s1,s2)
bool WorldSector_t_ForAllTrianglesInSphere_005CFCD0(WorldSector_t* self, const SearchSphere_t* sphere, void* callback, void* data);
// @abi 0x0060EA70 al(s0,s1,s2)
bool SphereTriangleRange_Callback_0060EA70(void* first, void* end, ColTriQuery_t* query);

// Probe
// @abi 0x00518330 void(ecx)
void CObstacleProbe_t_ClearDebugPoints_00518330(CObstacleProbe_t* self);
// @abi 0x00518100 void(ecx)
void CObstacleProbe_t_UpdateProbeShapes_00518100(CObstacleProbe_t* self);
// The first float is never read.
// @abi 0x00519620 void(ecx,s0:b,s1,s2,s3)
void CObstacleProbe_t_Probe_00519620(CObstacleProbe_t* self, bool keepPosition, float unused, float step, const Vec4* direction);

// Ped
// @abi 0x004891D0 eax(ecx)
int32_t CPedBodyAnim_t_IsSprinting_004891D0(CPedBodyAnim_t* self);
// @abi 0x0048C950 void(ecx,s0,s1)
void CPedBodyAnim_t_SetBodyState_0048C950(CPedBodyAnim_t* self, int32_t state, int32_t animId);
// @abi 0x0048E970 void(ecx,s0)
void CPedBodyAnim_t_ChangeState_0048E970(CPedBodyAnim_t* self, int32_t force);
// @abi 0x00506AE0 void(ecx,s0,s1)
void CPed_SetPosition_00506AE0(CPed* self, const Vec4* position, int32_t resetPhysics);
// @abi 0x004F95C0 void(ecx,s0,s1)
void CPed_SetPedFlag_004F95C0(CPed* self, uint32_t mask, int32_t on);
// @abi 0x004FE010 void(ecx,s0)
void CPed_StopTorsoAction_004FE010(CPed* self, int32_t endBlends);
// @abi 0x004F93B0 void(ecx,s0)
void CPed_SetStateBeforeClimb_004F93B0(CPed* self, int32_t state);
// @abi 0x004F84F0 void(ecx,s0)
void CPed_SetPedState_004F84F0(CPed* self, word_t state);

// @abi 0x005CD100 eax(ecx)
BspTriangleCheck_t* BspTriangleCheck_t_Constructor_005CD100(BspTriangleCheck_t* self);
void Sub_00635790();  // destructor of g_Lines, does nothing
void StaticDtorBspTriangleCheck_00636FC0();
}

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline Vec4& Row(Matrix& matrix, int32_t row)
{
    return *(Vec4*)matrix.m[row];
}

static inline Matrix& ModelMatrix(CEntity* entity)
{
    return ((Clump_t*)entity->clump)->rootFrame->local;
}

static inline Vec4& ForwardOf(CEntity* entity)
{
    return Row(ModelMatrix(entity), 2);
}

static inline uint32_t CollisionMask(CEntity* entity)
{
    return ((CTypeData*)entity->typeData)->collisionMask;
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

// ---- Sphere against entities ----

static void SetHitEntity(ColResult_t* result, CEntity* entity)
{
    result->entity = entity;
    result->hitKind = HIT_KIND_ENTITY;
    result->noResponse = (entity->flags & ENTITY_MESH_COLLISION) == ENTITY_MESH_COLLISION;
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

// Fills the query results with the entities the sphere touches, except those of `skipClasses`.
// `boundsOnly`: touching an entity's bounding sphere is enough. An entity with both lines and
// other shapes can give two results. Returns whether there are any.
// @fn 0x004DE2E0 eax(ecx,s0,s1)
extern "C" int32_t ColSphere_t_FindEntityHits_004DE2E0(ColSphere_t* self, uint32_t skipClasses, int32_t boundsOnly)
{
    ClearQueryResults_004DD7B0();
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, self);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (CollisionMask(entity) & skipClasses) {
            continue;
        }
        if (!g_IncludeClass100001_00704F64 && entity->classFlags == CLASS_100001) {
            continue;
        }
        float distance = NO_HIT_DISTANCE;
        if (g_QueryResultCount_0070526C >= MAX_QUERY_RESULTS - 1) {
            break;
        }

        CColData* colData = (CColData*)entity->collisionObject;
        ColSphereList_t* spheres = colData->instance->spheres;
        ColLineList_t* lines = colData->instance->lines;
        ColMesh_t* mesh = colData->instance->mesh;
        ColMesh_t* sharedMesh = colData->archetype->mesh;
        ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        if (!Sphere_HitSphere_004D85C0(self, colData->instance->boundSphere, result, &distance)) {
            continue;
        }

        if (boundsOnly || (!lines && !spheres && !mesh && !sharedMesh)) {
            result->queryShape = self;
            result->queryShapeType = SHAPE_SPHERE;
            result->hitShape = colData->instance->boundSphere;
            result->hitShapeType = SHAPE_SPHERE;
            result->distance = distance;
            result->entity = entity;
            result->hitKind = HIT_KIND_ENTITY;
            g_QueryResultCount_0070526C += 1;
            continue;
        }

        distance = NO_HIT_DISTANCE;
        if (lines && ColSphere_t_HitLineList_004DD8C0(self, lines, result, &distance)) {
            SetHitEntity(result, entity);
            g_QueryResultCount_0070526C += 1;
            result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        }

        distance = NO_HIT_DISTANCE;
        int32_t hit = 0;
        if (mesh) {
            hit = ColMesh_t_HitSphere_004DCD20(mesh, self, result, &distance);
        } else if (sharedMesh) {
            hit = ColSphere_t_HitEntityMesh_004DDF90(self, entity, sharedMesh, result, &distance);
        } else if (spheres) {
            hit = ColSphere_t_HitSphereList_004DD940(self, spheres, result, &distance);
        }
        if (hit) {
            SetHitEntity(result, entity);
            g_QueryResultCount_0070526C += 1;
        }
    }
    int32_t hasResults = g_QueryResultCount_0070526C != 0;
    FreeEntityList(entities);
    return hasResults;
}

static void ClearResult(ColResult_t* result)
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
}

static bool TouchesMesh(const ColSphere_t* sphere, const ColMesh_t* mesh)
{
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    for (uint32_t i = 0; i < mesh->triangleCount; i++) {
        if (Sphere_TestTriangle_004DA1E0(&mesh->triangles[i], sphere, &closest)) {
            return true;
        }
    }
    return false;
}

// The same for a mesh that is kept in the entity's own space.
static bool TouchesEntityMesh(const ColSphere_t* sphere, CEntity* entity, const ColMesh_t* mesh)
{
    ColSphere_t local = {};
    Frame_t* frame = ((Clump_t*)entity->clump)->rootFrame;
    if (frame->root->dirty) {
        Frame_t_UpdateIfDirty_005C0880(frame);
    }
    Matrix toLocal = {};
    toLocal.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&toLocal, &frame->world, false);

    float radius = sphere->radius;
    local.radius = radius;
    local.radiusSq = (float)((double)radius * radius);
    Vec3_Sub_0060D830(&local.centre, &sphere->centre, ((CColData*)entity->collisionObject)->matrix->m[3]);
    Vec3_Sub_0060D830(&local.prevCentre, &sphere->prevCentre, ((CColData*)entity->collisionObject)->matrix->m[3]);
    Vec3_RotateBy_00580390(&Whole(local.centre), &Whole(local.centre), &toLocal);
    Vec3_RotateBy_00580390(&Whole(local.prevCentre), &Whole(local.prevCentre), &toLocal);
    return TouchesMesh(&local, mesh);
}

// Does the sphere touch any entity, except those of `skipClasses`? Uses the next free query
// result as scratch space. Bug of the original: the first entity that only has a mesh in its own
// space decides the answer, the ones after it are not tested.
// @fn 0x004DE520 eax(ecx,s0)
extern "C" int32_t ColSphere_t_TestEntities_004DE520(ColSphere_t* self, uint32_t skipClasses)
{
    EntityList_t entities;
    InitEntityList(entities);
    EntityList_t_CollectInSphere_004E7C00(&entities, self);
    for (CEntity* entity = EntityList_t_First_007D8970(&entities); entity; entity = EntityList_t_Next_007D8A30(&entities)) {
        if (CollisionMask(entity) & skipClasses) {
            continue;
        }
        ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
        float distance = NO_HIT_DISTANCE;
        CColData* colData = (CColData*)entity->collisionObject;
        if (!Sphere_HitSphere_004D85C0(self, colData->instance->boundSphere, result, &distance)) {
            continue;
        }

        colData = (CColData*)entity->collisionObject;
        ColSphereList_t* spheres = colData->instance->spheres;
        ColLineList_t* lines = colData->instance->lines;
        ColMesh_t* mesh = colData->instance->mesh;
        ColMesh_t* sharedMesh = colData->archetype->mesh;

        distance = NO_HIT_DISTANCE;
        ClearResult(result);
        if (lines && ColSphere_t_HitLineList_004DD8C0(self, lines, result, &distance)) {
            FreeEntityList(entities);
            return 1;
        }

        distance = NO_HIT_DISTANCE;
        ClearResult(result);
        if (mesh) {
            if (TouchesMesh(self, mesh)) {
                FreeEntityList(entities);
                return 1;
            }
        } else if (sharedMesh) {
            int32_t touches = TouchesEntityMesh(self, entity, sharedMesh);
            FreeEntityList(entities);
            return touches;
        } else if (spheres && ColSphere_t_HitSphereList_004DD940(self, spheres, result, &distance)) {
            VectorFree_007CFF20(&entities);
            return 1;
        }
    }
    FreeEntityList(entities);
    return 0;
}

// ---- CObstacleProbe_t ----

// Do the ped's spheres touch anything where the probe is now? The contacts are kept.
// @fn 0x00518210 al(ecx)
extern "C" bool CObstacleProbe_t_TestSphere_00518210(CObstacleProbe_t* self)
{
    ClearSphereContacts_004DB490();
    ColSphereList_t* spheres = AT(ColSphereList_t*, self, 0xC);
    ColSphere_t* bound = AT(ColSphere_t*, self, 0x1C);
    return ColSphereList_t_Collide_004DCB40(spheres, PROBE_SKIPPED_CLASSES, bound) != 0;
}

// Starts climbing onto or over the obstacle that the probe found: puts the ped in front of it,
// facing it, at the height that fits one of the animations, and starts that animation.
// Does nothing if there is no obstacle to climb.
// @fn 0x00518940 void(ecx,s0,s1:b)
extern "C" void CObstacleProbe_t_StartClimbOver_00518940(CObstacleProbe_t* self, int32_t /*unused*/, bool fromCover)
{
    const int32_t& result = AT(int32_t, self, 0xD0);
    const Vec4& obstaclePosition = AT(Vec4, self, 0xE0);
    const bool& obstacleKnown = AT(bool, self, 0xF0);
    const Vec4& obstacleDirection = AT(Vec4, self, 0xF4);
    const bool& highVariant = AT(bool, self, 0x104);  // (?) chooses between two animations over a high obstacle
    float& animHeight = AT(float, self, 0x17C);       // (?) set only when climbing onto something
    // Which animation height is nearest to the obstacle's
    bool& isHeight10 = AT(bool, self, 0x180);
    bool& isHeight12 = AT(bool, self, 0x181);
    bool& isHeight20 = AT(bool, self, 0x182);
    bool& isHeight25 = AT(bool, self, 0x183);

    if (result == PROBE_REJECTED || result == PROBE_NO_ROOM || result == PROBE_NOTHING) {
        return;
    }
    CCharacterPhysics* physics = (CCharacterPhysics*)self->ped->physics;
    CPedBodyAnim_t* bodyAnim = self->ped->m_pBodyAnim;
    float speed = physics->minSpeed;
    bool inFullRun = CPedBodyAnim_t_IsSprinting_004891D0(bodyAnim) && speed >= 3.0f && self->maxClimb <= 1.3f;

    Vec4 position = Row(ModelMatrix(self->ped), 3);
    isHeight10 = false;
    isHeight12 = false;
    isHeight20 = false;
    isHeight25 = false;
    float above10 = (float)(self->maxClimb - 1.0);
    float above12 = (float)(self->maxClimb - (double)1.2f);
    float above14 = (float)(self->maxClimb - (double)1.4f);
    float above20 = (float)(self->maxClimb - 2.0);

    // Raise the ped by what the obstacle is higher than the animation expects.
    if ((float)fabs(above12) > (float)fabs(above10)) {
        isHeight10 = true;
        position.y += above10;
    } else if ((float)fabs(above14) > (float)fabs(above12)) {
        isHeight12 = true;
        position.y += above12;
    } else if ((float)fabs(above20) > (float)fabs(above14)) {
        position.y += above14;
    } else {
        float above25 = (float)(self->maxClimb - 2.5);
        float raise;
        if ((float)fabs(above25) > (float)fabs(above20)) {
            isHeight20 = true;
            raise = above20;
        } else {
            isHeight25 = true;
            raise = above25;
        }
        if (result == PROBE_CLIMB_ON_HIGH || result == PROBE_CLIMB_OVER_HIGH) {
            position.y += raise;
        }
    }

    self->climbingOn = false;
    if (obstacleKnown) {
        float gap = g_ProbeSphereRadius_0069C3C0;
        if (result == PROBE_CLIMB_OVER && (isHeight10 || isHeight12) && !inFullRun) {
            gap = (float)(gap + (double)0.1f);
        }
        Vec4 back;
        Vec4 start;
        Vec3Sub_00415CA0(&start, &obstaclePosition, VectorScale_00430900(&back, &obstacleDirection, gap));
        position.x = start.x;
        position.z = start.z;
    }
    if (result == PROBE_CLIMB_OVER_HIGH || result == PROBE_CLIMB_OVER) {
        position.y = (float)(position.y - (double)0.16f);
    }

    // Turn to the obstacle.
    Vec4 forward = {obstacleDirection.x, 0.0f, obstacleDirection.z, obstacleDirection.w};
    Vec3Normalise_0041A840(&forward);
    ForwardOf(self->ped) = forward;
    float heading = Vec3_HorizontalAngleTo_00580050(&forward, Vec4{0.0f, 0.0f, 1.0f, 0.0f});
    CPed* ped = self->ped;
    CallThis<void>(VFUNC(ped, 0x1C0), ped, heading, (int32_t)1);  // SetHeading
    CPed_SetPosition_00506AE0(self->ped, &position, 1);
    CColData_UpdateFromMatrix_004D1FE0((CColData*)self->ped->collisionObject);

    AT(int32_t, self->ped, 0x3D4) = 1;
    CPed_SetPedFlag_004F95C0(self->ped, 0x400, 1);
    CPed_SetPedFlag_004F95C0(self->ped, 0x800, 1);
    CPed_SetPedFlag_004F95C0(self->ped, 0x4000, 1);
    self->ped->turnDelta = 0.0f;
    AT(float, self->ped, 0x334) = 0.0f;
    CallThis<void>(VFUNC(physics, 0x44), physics);
    CPed_StopTorsoAction_004FE010(self->ped, 0);
    CPed_SetStateBeforeClimb_004F93B0(self->ped, self->ped->pedState);
    CPed_SetPedState_004F84F0(self->ped, PED_STATE_CLIMBING);
    CColData_IgnoreNonPedEntities_004D0EF0((CColData*)self->ped->collisionObject);
    ped = self->ped;
    CColData_IgnoreNonPedEntities_004D0EF0((CColData*)ped->collisionObject);
    ped->ledgeShapeForced = 1;
    AT(bool, physics, 0x94) = true;

    switch (result) {
    case PROBE_CLIMB_ON:
        if (isHeight10) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBON, 0x812);
            animHeight = 0.9f;
        } else if (isHeight12) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBON, 0x811);
            animHeight = 1.1f;
        } else {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBON, 0x813);
            animHeight = 1.29f;
        }
        self->climbingOn = true;
        break;
    case PROBE_CLIMB_OVER:
        if (inFullRun) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, 0x808);
        } else if (isHeight10) {
            if (fromCover) {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVERFROMCOVER, 0x817);
            } else {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, 0x809);
            }
        } else if (isHeight12) {
            if (fromCover) {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVERFROMCOVER, 0x818);
            } else {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, 0x80A);
            }
        } else {
            if (fromCover) {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVERFROMCOVER, 0x819);
            } else {
                CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, 0x80B);
            }
            self->climbingOn = true;  // only for this height
        }
        break;
    case PROBE_CLIMB_ON_HIGH:
        if (isHeight20) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBON, 0x814);
            animHeight = 1.895f;
        } else if (isHeight25) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBON, 0x815);
            animHeight = 2.4f;
        }
        self->climbingOn = true;
        break;
    case PROBE_CLIMB_OVER_HIGH:
        if (isHeight20) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, highVariant ? 0x80C : 0x80E);
        } else if (isHeight25) {
            CPedBodyAnim_t_SetBodyState_0048C950(bodyAnim, BT_JUMP_CLIMBOVER, highVariant ? 0x80D : 0x80F);
        }
        self->climbingOn = true;
        break;
    }
    bodyAnim->m_blendDone = 1;
    CPedBodyAnim_t_ChangeState_0048E970(bodyAnim, 0);
}

// Forgets what the last probe found.
// @fn 0x00519060 void(ecx)
extern "C" void CObstacleProbe_t_Reset_00519060(CObstacleProbe_t* self)
{
    self->maxClimb = 0.0f;
    AT(int32_t, self, 0xD0) = PROBE_NOTHING;
    AT(float, self, 0xD8) = 0.0f;  // furthest
    self->hit = false;
    AT(bool, self, 0x180) = false;
    self->highestY = -NO_HIT_DISTANCE;
    AT(bool, self, 0x181) = false;
    AT(bool, self, 0x182) = false;
    AT(bool, self, 0x183) = false;
    CObstacleProbe_t_ClearDebugPoints_00518330(self);
}

// Would the ped reach something to climb if it jumped forward now? Moves the probe along the
// jump, in steps of 1/30 second, until it touches something, and from there looks for a way up.
// `running` (exactly 1) takes the speed of a jump from a run.
// @fn 0x0051BFD0 void(ecx,s0)
extern "C" void CObstacleProbe_t_ProbeForward_0051BFD0(CObstacleProbe_t* self, int32_t running)
{
    int32_t& result = AT(int32_t, self, 0xD0);
    bool& hitAtOnce = AT(bool, self, 0x11C);
    const ColResult_t* earlierContact = &AT(ColResult_t, self, 0x124);

    CObstacleProbe_t_Reset_00519060(self);
    const CCharacterPhysTypeData* physicsType = (const CCharacterPhysTypeData*)((CTypeData*)self->ped->typeData)->physicsTypeData;
    float forwardSpeed = physicsType->jumpForwardVelocity;
    if (running == 1) {
        forwardSpeed = physicsType->jumpForwardFromRunVelocity;
    }
    float jumpForce = (float)(physicsType->jumpForce * (double)0.55f);

    Matrix_Assign_0057E6F0(self->matrix, &ModelMatrix(self->ped));
    self->matrix->m[3][1] = (float)(self->matrix->m[3][1] - (double)0.1f);
    float startY = self->matrix->m[3][1];
    if (self->hit) {  // never, Reset has just cleared it
        Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&offset, &earlierContact->normal, g_ProbeSphereRadius_0069C3C0);
        Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&start, &earlierContact->point, &offset);
        startY = self->matrix->m[3][1];
        start.y = startY;
        Row(*self->matrix, 3) = start;
    }
    self->startY = startY;

    Vec4 localVelocity = {0.0f, 0.0f, 0.0f, 0.0f};
    localVelocity.y = (float)(((CPointMassPhysics*)self->ped->physics)->velocity[1] - (double)0.8333333730697632f);
    localVelocity.z = forwardSpeed;
    Vec4 velocity = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_RotateBy_00580390(&velocity, &localVelocity, self->matrix);
    Vec4 jump = {0.0f, (float)(jumpForce * 25.0), 0.0f, 0.0f};
    Vec3_Add_0060D800(&velocity, &velocity, &jump);

    float previousY = self->startY;
    bool falling = false;
    hitAtOnce = false;
    int32_t step = 0;
    while (true) {
        Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&move, &velocity, 0.03333333507180214f);
        float* position = self->matrix->m[3];
        Vec3_Add_0060D800(position, position, &move);
        if (step > 3) {
            Vec4 gravity = {0.0f, -0.8333333730697632f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&velocity, &velocity, &gravity);
            if (velocity.y < -30.0f) {
                velocity.y = -30.0f;
            }
        }
        CObstacleProbe_t_UpdateProbeShapes_00518100(self);
        if (!falling && previousY > self->matrix->m[3][1]) {
            falling = true;
        }
        previousY = self->matrix->m[3][1];
        if (CObstacleProbe_t_TestSphere_00518210(self)) {
            break;
        }
        step++;
        if (step >= 50) {
            self->hit = false;
            return;
        }
    }

    ColResult_t* contact = g_SphereContacts_00705140[0];
    if (step < 2) {
        hitAtOnce = true;
    }
    // A ceiling, or something that is only touched on the way down
    if (contact->normal.y < -0.2f || falling) {
        result = PROBE_REJECTED;
        self->hit = false;
        return;
    }

    // Go on against the surface, or straight ahead if that is level or faces away.
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&direction, &contact->normal);
    direction.y = 0.0f;
    if (Vec3_LengthSquared_0060DA30(&direction) < 0.1f) {
        direction = ForwardOf(self->ped);
    }
    if (!IsNearlyZero(direction)) {
        float scale = (float)(1.0 / (double)Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    if (Vec3_Dot_0060D8E0(&ForwardOf(self->ped), &direction) < 0.0f) {
        direction = ForwardOf(self->ped);
    }
    CObstacleProbe_t_Probe_00519620(self, true, 3.0f, 0.1f, &direction);
    if (result != PROBE_REJECTED) {
        if (0.0f > AT(float, self, 0xD8)) {  // furthest
            result = PROBE_NO_ROOM;
        }
        if (0.0f > self->maxClimb) {
            result = PROBE_NO_ROOM;
        }
    }
    self->hit = false;
}

// ---- World triangles ----

// Called for every world sector near a sphere: goes through its triangles. False stops the query.
// @fn 0x0060EBC0 al(s0,s1,s2)
extern "C" bool SphereSector_Callback_0060EBC0(const SearchSphere_t* sphere, WorldSector_t* sector, ColTriQuery_t* query)
{
    query->sector = sector;
    return WorldSector_t_ForAllTrianglesInSphere_005CFCD0(sector, sphere, (void*)&SphereTriangleRange_Callback_0060EA70, query);
}

// ---- Start-up ----

// Constructs seven lines.
// @fn 0x00632590 void()
extern "C" void StaticInit_632590_00632590()
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    for (int32_t i = 0; i < NUM_START_LINES; i++) {
        ColLine_t& line = g_Lines_006DDDF0[i];
        Whole(line.Start) = zero;
        Whole(line.End) = zero;
        Whole(line.Direction) = zero;
        Whole(line.Delta) = zero;
        line.Length = 0.0f;
        line.LengthSquared = 0.0f;
    }
    atexit(Sub_00635790);
}

// @fn 0x006350E0 void()
extern "C" void StaticInitBspTriangleCheck_006350E0()
{
    BspTriangleCheck_t_Constructor_005CD100(&g_BspTriangleCheck_0078B2B8);
    atexit(StaticDtorBspTriangleCheck_00636FC0);
}
