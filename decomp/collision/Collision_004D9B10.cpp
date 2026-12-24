// The closest point on a triangle, the test of a list of spheres against the shapes of one
// entity, and the loading of one collision archetype from the level's collision file.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColCylinderList_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/String_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float NEARLY_ZERO = 1e-5f;
static const uint32_t MAX_CONTACTS = 80;

enum {
    ENTITY_MESH_COLLISION = 8,  // CEntity::flags
    SHAPE_SPHERE = 1,
    SHAPE_TRIANGLE = 2,
    SHAPE_IGNORED = 12,
    HIT_KIND_ENTITY = 8,
};

// The ledge a ped hangs from has shapes made here, not those of the file.
static const int32_t NUM_LEDGE_SPHERES = 6;
static const float LEDGE_SPHERE_RADIUS = 0.4f;
static const float LEDGE_SPHERE_RADIUS_SQ = 0.16000001f;
static const float FOOT_CYLINDER_HEIGHT = 0.15f;

// A sphere as the collision file stores it.
struct StreamSphere {
    Vec4 centre;
    float radius;
};
MH2_SIZE(StreamSphere, 0x14);

struct Vec4Pair {
    Vec4 a;
    Vec4 b;
};
MH2_SIZE(Vec4Pair, 0x20);

extern "C" {
// Contacts of spheres: an array of pointers to preallocated results, and how many are in use
extern ColResult_t** g_SphereContacts_00705140;
extern uint32_t g_SphereContactCount_00705144;
extern float g_SweepLength_0070637C;  // set by ColSphere_t_BeginSweep
extern PtrList_t g_CollisionArchetypes_00758650;

// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x00556F10 eax(ecx,s0)
void* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);

// Vectors: these read and write three floats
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

// Tests of spheres
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DDE70 eax(s0)
Vec4* ColSphere_t_BeginSweep_004DDE70(ColSphere_t* sphere);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);
// @abi 0x004D85C0 eax(s0,s1,s2,s3)
int32_t Sphere_HitSphere_004D85C0(ColSphere_t* sphere, ColSphere_t* other, ColResult_t* result, float* distance);
// @abi 0x0041EE27 eax(s0,s1,s2,s3)
int32_t Sphere_HitTriangleFast_0041EE27(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x0041F086 eax(s0,s1,s2,s3)
int32_t Sphere_HitTriangle_0041F086(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);

// Making of shapes
// @abi 0x007D8D10 eax(ecx)
ColArchetype_t* ColArchetype_t_Constructor_007D8D10(ColArchetype_t* self);
// @abi 0x004D0CA0 void(ecx)
void ColArchetype_t_Destructor_004D0CA0(ColArchetype_t* self);
// @abi 0x004D0990 void(ecx,s0)
void ColArchetype_t_SetLines_004D0990(ColArchetype_t* self, ColLineList_t* lines);
// @abi 0x004D1050 eax(ecx,s0)
ColSphere_t* ColSphere_t_CopyFrom_004D1050(ColSphere_t* self, const StreamSphere* other);
// @abi 0x004DBA10 void(ecx,s0)
void ColSphereList_t_Alloc_004DBA10(ColSphereList_t* self, uint32_t count);
// @abi 0x004DB0E0 void(ecx,s0)
void ColLineList_t_Alloc_004DB0E0(ColLineList_t* self, uint32_t count);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004DEF60 eax(ecx,s0,s1,s2)
ColCylinder_t* ColCylinder_t_Set_004DEF60(ColCylinder_t* self, const Vec4* centre, float radius, float height);
// @abi 0x004DF0C0 void(ecx,s0)
void ColCylinderList_t_Alloc_004DF0C0(ColCylinderList_t* self, uint32_t count);
// Copies a whole ColCylinder_t.
// @abi 0x004E8A80 eax(ecx,s0)
void* CopyBounds_004E8A80(ColCylinder_t* self, const ColCylinder_t* other);
// @abi 0x004DCE40 void(ecx,s0)
void ColMesh_t_AllocVertices_004DCE40(ColMesh_t* self, uint32_t count);
// @abi 0x004DCCA0 void(ecx,s0)
void ColMesh_t_AllocTriangles_004DCCA0(ColMesh_t* self, uint32_t count);
// @abi 0x004DEA80 void(ecx)
void ColTriangle_t_ComputeNormal_004DEA80(ColTriangle_t* self);
// @abi 0x004DE980 void(ecx)
void ColTriangle_t_ComputeDominantAxis_004DE980(ColTriangle_t* self);

// The collision file; `stream` points at the read position
// @abi 0x004E90C0 eax(s0)
word_t Stream_ReadInt_004E90C0(uint8_t** stream);
// @abi 0x004E95A0 eax(s0,s1)
StreamSphere* Stream_ReadSphere_004E95A0(StreamSphere* out, uint8_t** stream);
// @abi 0x004E95E0 eax(esi,eax)
Vec4Pair* Stream_ReadBox_004E95E0(Vec4Pair* out, uint8_t** stream);
// @abi 0x004E9660 eax(ebx,eax)
Vec4Pair* Stream_ReadLine_004E9660(Vec4Pair* out, uint8_t** stream);
// Copies three floats and returns where the source continues.
// @abi 0x0057FF10 eax(ecx,s0)
uint8_t* Vec3_Assign_0057FF10(Vec4* self, const uint8_t* source);
}

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline const Vec4& Whole(const Vec3& v)
{
    return *(const Vec4*)&v;
}

// Finds the point of the triangle that is closest to the sphere's centre, and the square of its
// distance. The triangle is v0 + s * edge0 + t * edge1 with s, t >= 0 and s + t <= 1; the signs
// of s, t and 1 - s - t at the closest point of the plane tell which edge or corner to look at.
// @fn 0x004D9B10 void(s0,s1,s2,s3)
extern "C" void Triangle_ClosestPoint_004D9B10(const ColSphere_t* sphere, const ColTriangle_t* triangle, float* distanceSq, Vec4* closest)
{
    Vec4 edge0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&edge0, triangle->v1, triangle->v0);
    Vec4 edge1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&edge1, triangle->v2, triangle->v0);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, triangle->v0, &sphere->centre);

    // squared distance = a*s*s + 2*b*s*t + c*t*t + 2*d*s + 2*e*t + offsetSq
    const double a = Vec3_LengthSquared_0060DA30(&edge0);
    const double b = Vec3_Dot_0060D8E0(&edge0, &edge1);
    const double c = Vec3_LengthSquared_0060DA30(&edge1);
    const double d = Vec3_Dot_0060D8E0(&offset, &edge0);
    const double e = Vec3_Dot_0060D8E0(&offset, &edge1);
    const double offsetSq = Vec3_LengthSquared_0060DA30(&offset);

    const float determinant = (float)fabs((float)(a * c - b * b));
    float s = (float)(b * e - c * d);
    float t = (float)(b * d - a * e);
    float result = (float)offsetSq;

    auto distanceAt = [&]() {
        return (float)((s * (a * s + b * t + 2.0 * d) + t * (b * s + c * t + 2.0 * e)) + offsetSq);
    };
    // The corners v1 (s = 1) and v2 (t = 1)
    auto takeCorner1 = [&]() {
        s = 1.0f;
        t = 0.0f;
        result = (float)(2.0 * d + a + offsetSq);
    };
    auto takeCorner2 = [&]() {
        s = 0.0f;
        t = 1.0f;
        result = (float)(2.0 * e + c + offsetSq);
    };
    // A point on edge0 (t = 0) or edge1 (s = 0), or the corner v0. The caller says whether the
    // far corner is the closest point; that counts only when v0 is not.
    auto takeEdge0 = [&](bool pastEnd) {
        t = 0.0f;
        if (0.0 <= d) {
            s = 0.0f;
        } else if (pastEnd) {
            takeCorner1();
        } else {
            s = (float)(-d / a);
            result = (float)(s * d + offsetSq);
        }
    };
    auto takeEdge1 = [&](bool pastEnd) {
        s = 0.0f;
        if (0.0 <= e) {
            t = 0.0f;
        } else if (pastEnd) {
            takeCorner2();
        } else {
            t = (float)(-e / c);
            result = (float)(e * t + offsetSq);
        }
    };
    // A point on the edge from v1 to v2; `numerator` over the edge's squared length is s.
    auto takeFarEdge = [&](float numerator) {
        float denominator = (float)(a - 2.0 * b + c);
        if (denominator <= numerator) {
            takeCorner1();
        } else {
            s = numerator / denominator;
            t = (float)(1.0 - s);
            result = distanceAt();
        }
    };

    if (determinant >= (double)s + t) {
        if (s < 0.0f) {
            if (t < 0.0f && d < 0.0) {
                takeEdge0(-d >= a);
            } else {
                takeEdge1(-e >= c);
            }
        } else if (t < 0.0f) {
            takeEdge0(-d >= a);
        } else {
            // inside the triangle
            float inverse = (float)(1.0 / determinant);
            s = inverse * s;
            t = inverse * t;
            result = distanceAt();
        }
    } else if (s < 0.0f) {
        float along0 = (float)(d + b);
        float along1 = (float)(e + c);
        if (along0 < along1) {
            takeFarEdge(along1 - along0);
        } else if (along1 <= 0.0f) {
            takeCorner2();
        } else {
            takeEdge1(false);
        }
    } else if (t < 0.0f) {
        float along1 = (float)(e + b);
        float along0 = (float)(d + a);
        if (along1 < along0) {
            // like takeFarEdge, seen from v2
            float numerator = along0 - along1;
            float denominator = (float)(a - 2.0 * b + c);
            if (denominator <= numerator) {
                takeCorner2();
            } else {
                t = numerator / denominator;
                s = (float)(1.0 - t);
                result = distanceAt();
            }
        } else if (along0 <= 0.0f) {
            takeCorner1();
        } else {
            takeEdge0(false);
        }
    } else {
        float numerator = (float)(e + c - b - d);
        if (numerator <= 0.0f) {
            takeCorner2();
        } else {
            takeFarEdge(numerator);
        }
    }

    Vec4 along1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&along1, &edge1, t);
    Vec4 along0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&along0, &edge0, s);
    Vec4 onEdge0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&onEdge0, triangle->v0, &along0);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &onEdge0, &along1);
    *closest = point;
    *distanceSq = (float)fabs(result);
}

// ---- Spheres against one entity ----

static inline bool IsNearlyZero(const Vec3& v)
{
    return (float)fabs(v.x) <= NEARLY_ZERO && (float)fabs(v.y) <= NEARLY_ZERO && (float)fabs(v.z) <= NEARLY_ZERO;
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

static inline ColResult_t* NextContact()
{
    return g_SphereContacts_00705140[g_SphereContactCount_00705144];
}

// Fills in everything but the point and the normal of the contact at the end of the list. It
// joins the list when the count goes up.
static inline void DescribeContact(ColSphere_t* sphere, int32_t hitShapeType, void* hitShape, CEntity* entity, float distance)
{
    ColResult_t* contact = NextContact();
    contact->queryShapeType = SHAPE_SPHERE;
    contact->hitShapeType = hitShapeType;
    contact->noResponse = (entity->flags & ENTITY_MESH_COLLISION) != 0;
    contact->distance = distance;
    contact->queryShape = sphere;
    contact->hitShape = hitShape;
    contact->entity = entity;
    contact->hitKind = HIT_KIND_ENTITY;
}

// A sphere that moves further than its radius in one step takes the test along its path.
static inline int32_t HitTriangle(ColSphere_t* sphere, float radius, ColTriangle_t* triangle, ColResult_t* result, float* distance)
{
    if (radius < g_SweepLength_0070637C) {
        return Sphere_HitTriangleFast_0041EE27(sphere, triangle, result, distance);
    }
    return Sphere_HitTriangle_0041F086(sphere, triangle, result, distance);
}

// The three searches add a contact for every hit and stop when the list is full.

// Mesh whose triangles are already in world space.
static inline void CollideWithWorldMesh(ColSphereList_t* self, CEntity* entity, ColMesh_t* mesh, const ColSphere_t* bound)
{
    for (uint32_t i = 0; i < self->count; i++) {
        ColSphere_t_BeginSweep_004DDE70(ColSphereList_t_GetSphere_004DB640(self, i));
        if (!Sphere_TestSphere_004D8540(bound, ColSphereList_t_GetSphere_004DB640(self, i))) {
            continue;
        }
        for (uint32_t j = 0; j < mesh->triangleCount; j++) {
            float distance = NO_HIT_DISTANCE;
            float radius = ColSphereList_t_GetSphere_004DB640(self, i)->radius;
            ColResult_t* contact = NextContact();
            ColTriangle_t* triangle = &mesh->triangles[j];
            if (!HitTriangle(ColSphereList_t_GetSphere_004DB640(self, i), radius, triangle, contact, &distance)) {
                continue;
            }
            DescribeContact(ColSphereList_t_GetSphere_004DB640(self, i), SHAPE_TRIANGLE, &mesh->triangles[j], entity, distance);
            g_SphereContactCount_00705144 += 1;
            if (g_SphereContactCount_00705144 >= MAX_CONTACTS) {
                return;
            }
        }
    }
}

// Mesh in the entity's own space: the spheres are moved there and the contacts back.
static inline void CollideWithLocalMesh(ColSphereList_t* self, CEntity* entity, ColMesh_t* mesh, const ColSphere_t* bound)
{
    const Matrix* matrix = &((Clump_t*)entity->clump)->rootFrame->local;
    const Vec4* position = (const Vec4*)matrix->m[3];
    Matrix inverse = {};
    inverse.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&inverse, matrix, false);

    ColSphere_t local = {};
    for (uint32_t i = 0; i < self->count; i++) {
        ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self, i);
        if (!Sphere_TestSphere_004D8540(sphere, bound)) {
            continue;
        }
        float radius = sphere->radius;
        local.radius = radius;
        local.radiusSq = radius * radius;
        Vec3_Sub_0060D830(&local.centre, &sphere->centre, position);
        Vec3_Sub_0060D830(&local.prevCentre, &sphere->prevCentre, position);
        Vec3_RotateBy_00580390(&Whole(local.centre), &Whole(local.centre), &inverse);
        Vec3_RotateBy_00580390(&Whole(local.prevCentre), &Whole(local.prevCentre), &inverse);
        ColSphere_t_BeginSweep_004DDE70(&local);

        for (uint32_t j = 0; j < mesh->triangleCount; j++) {
            float distance = NO_HIT_DISTANCE;
            if (!HitTriangle(&local, local.radius, &mesh->triangles[j], NextContact(), &distance)) {
                continue;
            }
            DescribeContact(sphere, SHAPE_TRIANGLE, &mesh->triangles[j], entity, distance);
            Vec4* point = &Whole(NextContact()->point);
            Vec3_TransformBy_00580410(point, point, matrix);
            Vec4* normal = &Whole(NextContact()->normal);
            Vec3_RotateBy_00580390(normal, normal, matrix);
            g_SphereContactCount_00705144 += 1;
            if (g_SphereContactCount_00705144 >= MAX_CONTACTS) {
                return;
            }
        }
    }
}

static inline void CollideWithSpheres(ColSphereList_t* self, CEntity* entity, ColSphereList_t* others)
{
    for (uint32_t i = 0; i < self->count; i++) {
        for (uint32_t j = 0; j < others->count; j++) {
            float distance = NO_HIT_DISTANCE;
            ColResult_t* contact = NextContact();
            ColSphere_t* other = ColSphereList_t_GetSphere_004DB640(others, j);
            if (!Sphere_HitSphere_004D85C0(ColSphereList_t_GetSphere_004DB640(self, i), other, contact, &distance)) {
                continue;
            }
            ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(self, i);
            DescribeContact(sphere, SHAPE_SPHERE, ColSphereList_t_GetSphere_004DB640(others, j), entity, distance);
            g_SphereContactCount_00705144 += 1;
            if (g_SphereContactCount_00705144 >= MAX_CONTACTS) {
                return;
            }
        }
    }
}

// Tests the spheres against the entity's mesh, or its spheres if it has no mesh. All hits are
// merged into one new sphere contact with their average point and summed up, normalized normal;
// the rest of that contact (shapes, distance) is the first hit's. Returns whether there was a hit.
// @fn 0x0042C173 eax(ecx,s0)
extern "C" int32_t ColSphereList_t_CollideEntity_0042C173(ColSphereList_t* self, CEntity* entity)
{
    const uint32_t first = g_SphereContactCount_00705144;
    if (first >= MAX_CONTACTS) {
        return 0;
    }

    const CColData* colData = (const CColData*)entity->collisionObject;
    ColMesh_t* mesh = colData->archetype->mesh;
    ColMesh_t* worldMesh = colData->instance->mesh;
    ColSphereList_t* spheres = colData->instance->spheres;
    const ColSphere_t* bound = colData->instance->boundSphere;
    if (mesh) {
        if ((entity->flags & ENTITY_MESH_COLLISION) && worldMesh) {
            CollideWithWorldMesh(self, entity, worldMesh, bound);
        } else {
            CollideWithLocalMesh(self, entity, mesh, bound);
        }
    } else if (spheres) {
        CollideWithSpheres(self, entity, spheres);
    } else {
        return 0;
    }

    if (g_SphereContactCount_00705144 <= first) {
        return 0;
    }

    Vec4 normalSum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 pointSum = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t numHits = 0;
    for (uint32_t i = first; i < g_SphereContactCount_00705144; i++) {
        const ColResult_t* contact = g_SphereContacts_00705140[i];
        if (contact->hitShapeType == SHAPE_IGNORED) {
            continue;
        }
        Vec4 normal = Whole(contact->normal);
        if (contact->hitShapeType == SHAPE_SPHERE) {
            // bigger spheres count for more
            const ColSphere_t* hitSphere = (const ColSphere_t*)contact->hitShape;
            const ColSphere_t* querySphere = (const ColSphere_t*)contact->queryShape;
            Vec3_Scale_0060D860(&normal, &normal, hitSphere->radiusSq + querySphere->radiusSq);
        }
        Vec3_Add_0060D800(&pointSum, &pointSum, &g_SphereContacts_00705140[i]->point);
        Vec3_Add_0060D800(&normalSum, &normalSum, &normal);
        numHits++;
    }
    if (numHits == 0) {
        return 0;
    }

    Vec3_Scale_0060D860(&pointSum, &pointSum, (float)(1.0 / (float)numHits));
    if (normalSum.x == 0.0f && normalSum.y == 0.0f && normalSum.z == 0.0f) {
        normalSum = Whole(g_SphereContacts_00705140[first]->normal);
    }

    ColResult_t* merged = g_SphereContacts_00705140[first];
    Whole(merged->point) = pointSum;
    Whole(merged->normal) = normalSum;
    if (!IsNearlyZero(merged->normal)) {
        float length = Vec3_Length_0060DA40(&merged->normal);
        Vec3_Scale_0060D860(&merged->normal, &merged->normal, (float)(1.0 / length));
    }

    for (uint32_t i = first + 1; i < g_SphereContactCount_00705144; i++) {
        ClearResult(g_SphereContacts_00705140[i]);
    }
    g_SphereContactCount_00705144 = first + 1;
    return 1;
}

// ---- Loading ----

// new T for a type whose constructor clears all fields.
template <typename T>
static inline T* NewCleared()
{
    T* object = (T*)Mem_Alloc_00580ED0(sizeof(T));
    if (object) {
        *object = T{};
    }
    return object;
}

// A new box is empty: its minimum is above its maximum.
static inline ColBox_t* NewBox()
{
    ColBox_t* box = (ColBox_t*)Mem_Alloc_00580ED0(sizeof(ColBox_t));
    if (box) {
        Whole(box->min) = Vec4{1.0f, 1.0f, 1.0f, 0.0f};
        Whole(box->max) = Vec4{-1.0f, -1.0f, -1.0f, 0.0f};
    }
    return box;
}

static inline ColCylinderList_t* NewCylinderList()
{
    ColCylinderList_t* list = (ColCylinderList_t*)Mem_Alloc_00580ED0(sizeof(ColCylinderList_t));
    if (list) {
        list->cylinders = nullptr;
        list->count = 0;
        list->transformed = 0;  // the original leaves `matrix` unset
    }
    return list;
}

// Archetypes of peds, which also get a cylinder at the feet.
static inline bool IsPedPose(String_t* name)
{
    return String_t_Equals_005FDA80(name, "stand") || String_t_Equals_005FDA80(name, "crouch") || String_t_Equals_005FDA80(name, "crawl")
        || String_t_Equals_005FDA80(name, "grabledge") || String_t_Equals_005FDA80(name, "jump");
}

static inline void MakeFootCylinder(ColCylinder_t* cylinder, ColArchetype_t* archetype)
{
    Vec4 centre = {0.0f, FOOT_CYLINDER_HEIGHT, 0.0f, 0.0f};
    const ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(archetype->spheres, 0);
    ColCylinder_t_Set_004DEF60(cylinder, &centre, (float)(sphere->radius * 0.25), FOOT_CYLINDER_HEIGHT);
}

// Assignment of a cylinder; the same as CopyBounds.
static inline void CopyCylinder(ColCylinder_t* self, const ColCylinder_t* other)
{
    Whole(self->axis) = Whole(other->axis);
    Whole(self->centre) = Whole(other->centre);
    Whole(self->prevCentre) = Whole(other->prevCentre);
    self->radius = other->radius;
    AT(float, self, 0x34) = AT(const float, other, 0x34);
    self->height = other->height;

    CSphere_t* bound = (CSphere_t*)&self->boundCentre;
    const CSphere_t* otherBound = (const CSphere_t*)&other->boundCentre;
    bound->radius = otherBound->radius;
    bound->radiusSquared = otherBound->radius * otherBound->radius;
    Whole(bound->centre) = Whole(otherBound->centre);
    Whole(bound->centreCopy) = Whole(bound->centre);
}

// The shapes of a ped that hangs from a ledge: a column of six spheres and an empty line.
static inline void MakeLedgeShapes(ColArchetype_t* archetype)
{
    ColSphere_t* bound = NewCleared<ColSphere_t>();
    bound->radius = 1.0f;  // no check for a failed allocation, here and below
    bound->radiusSq = 1.0f;
    Whole(bound->centre) = Vec4{0.0f, 1.0f, 0.0f, 0.0f};
    archetype->boundSphere = bound;

    // The corners have z swapped, but the box is cleared further down anyway.
    ColBox_t* box = NewBox();
    Whole(box->min) = Vec4{-0.4f, 0.0f, 0.4f, 0.0f};
    Whole(box->max) = Vec4{0.4f, 3.5f, -0.4f, 0.0f};
    archetype->box = box;

    ColSphereList_t* spheres = NewCleared<ColSphereList_t>();
    archetype->spheres = spheres;
    ColSphereList_t_Alloc_004DBA10(spheres, NUM_LEDGE_SPHERES);
    for (int32_t i = 0; i < NUM_LEDGE_SPHERES; i++) {
        ColSphere_t* sphere = &spheres->spheres[i];
        float fraction = (float)(i / 6.0);
        float height = (float)(fraction * 2.1999999284744263 + 0.8999999761581421);
        Whole(sphere->centre) = Vec4{0.0f, height, 0.0f, 0.0f};
        sphere->radius = LEDGE_SPHERE_RADIUS;
        sphere->radiusSq = LEDGE_SPHERE_RADIUS_SQ;
    }

    ColLineList_t* lines = NewCleared<ColLineList_t>();
    ColArchetype_t_SetLines_004D0990(archetype, lines);
    ColLineList_t_Alloc_004DB0E0(lines, 1);
    ColLine_t* line = &lines->lines[0];
    Whole(line->Start) = Vec4{0.0f, 0.7f, 0.0f, 0.0f};
    Whole(line->End) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    ColLine_t_UpdateDirection_00414CD0(line);

    Whole(archetype->box->max) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(archetype->box->min) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
}

static inline int32_t ReadCount(uint8_t** stream)
{
    return (int32_t)Stream_ReadInt_004E90C0(stream);
}

// Archetypes can have boxes in the file, but the game does not use them.
static inline void SkipBoxes(uint8_t** stream)
{
    Vec4Pair box;
    for (int32_t left = ReadCount(stream); left > 0; left--) {
        Stream_ReadBox_004E95E0(&box, stream);
    }
}

// Reads past an archetype. Triangles are not skipped, so there must be none.
static inline void SkipArchetype(uint8_t** stream)
{
    StreamSphere sphere;
    Stream_ReadSphere_004E95A0(&sphere, stream);
    Vec4Pair pair;
    Stream_ReadBox_004E95E0(&pair, stream);
    for (int32_t left = ReadCount(stream); left > 0; left--) {
        Stream_ReadSphere_004E95A0(&sphere, stream);
        Stream_ReadInt_004E90C0(stream);
    }
    for (int32_t left = ReadCount(stream); left > 0; left--) {
        Stream_ReadLine_004E9660(&pair, stream);
    }
    SkipBoxes(stream);
    Vec4 vertex = {0.0f, 0.0f, 0.0f, 0.0f};
    for (int32_t left = ReadCount(stream); left > 0; left--) {
        *stream = Vec3_Assign_0057FF10(&vertex, *stream);
    }
    Stream_ReadInt_004E90C0(stream);
}

// Each of these returns the number of shapes in the file.

static inline int32_t ReadSpheres(ColArchetype_t* archetype, uint8_t** stream)
{
    int32_t count = ReadCount(stream);
    if (count > 0) {
        ColSphereList_t* list = NewCleared<ColSphereList_t>();
        archetype->spheres = list;
        ColSphereList_t_Alloc_004DBA10(list, (uint32_t)count);
        for (int32_t i = 0; i < count; i++) {
            StreamSphere buffer;
            StreamSphere source = *Stream_ReadSphere_004E95A0(&buffer, stream);
            ColSphere_t* sphere = &list->spheres[i];
            Whole(sphere->centre) = source.centre;
            sphere->radius = source.radius;
            sphere->radiusSq = source.radius * source.radius;
            Stream_ReadInt_004E90C0(stream);  // not used
        }
    }
    return count;
}

static inline int32_t ReadLines(ColArchetype_t* archetype, uint8_t** stream)
{
    int32_t count = ReadCount(stream);
    if (count > 0) {
        ColLineList_t* list = NewCleared<ColLineList_t>();
        ColArchetype_t_SetLines_004D0990(archetype, list);
        ColLineList_t_Alloc_004DB0E0(list, (uint32_t)count);
        for (int32_t i = 0; i < count; i++) {
            Vec4Pair buffer;
            Vec4Pair source = *Stream_ReadLine_004E9660(&buffer, stream);
            ColLine_t* line = &list->lines[i];
            Whole(line->Start) = source.a;
            Whole(line->End) = source.b;
            ColLine_t_UpdateDirection_00414CD0(line);
        }
    }
    return count;
}

// Also sets the archetype's box to the one around the vertices and the origin. The box read from
// the file is lost; without a mesh the box ends up as just the origin.
static inline int32_t ReadVertices(ColArchetype_t* archetype, uint8_t** stream)
{
    Vec4 max = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 min = {0.0f, 0.0f, 0.0f, 0.0f};
    int32_t count = ReadCount(stream);
    if (count > 0) {
        ColMesh_t* mesh = NewCleared<ColMesh_t>();
        archetype->mesh = mesh;
        ColMesh_t_AllocVertices_004DCE40(mesh, (uint32_t)count);
        Vec4 vertex = {0.0f, 0.0f, 0.0f, 0.0f};
        for (int32_t i = 0; i < count; i++) {
            *stream = Vec3_Assign_0057FF10(&vertex, *stream);
            ((Vec4*)mesh->vertices)[i] = vertex;
            max.x = vertex.x < max.x ? max.x : vertex.x;
            max.y = vertex.y < max.y ? max.y : vertex.y;
            max.z = vertex.z < max.z ? max.z : vertex.z;
            min.x = min.x < vertex.x ? min.x : vertex.x;
            min.y = min.y < vertex.y ? min.y : vertex.y;
            min.z = min.z < vertex.z ? min.z : vertex.z;
        }
    }
    Whole(archetype->box->max) = max;
    Whole(archetype->box->min) = min;
    return count;
}

static inline int32_t ReadTriangles(ColArchetype_t* archetype, uint8_t** stream)
{
    int32_t count = ReadCount(stream);
    if (count > 0) {
        ColMesh_t* mesh = archetype->mesh;
        ColMesh_t_AllocTriangles_004DCCA0(mesh, (uint32_t)count);
        for (int32_t i = 0; i < count; i++) {
            int32_t index0 = ReadCount(stream);
            int32_t index1 = ReadCount(stream);
            int32_t index2 = ReadCount(stream);
            int32_t* indices = &mesh->indices[3 * i];
            indices[0] = index0;
            indices[1] = index1;
            indices[2] = index2;

            Vec4* vertices = (Vec4*)mesh->vertices;
            ColTriangle_t* triangle = &mesh->triangles[i];
            triangle->v0 = (Vec3*)&vertices[index0];
            triangle->v1 = (Vec3*)&vertices[index1];
            triangle->v2 = (Vec3*)&vertices[index2];
            ColTriangle_t_ComputeNormal_004DEA80(triangle);
            triangle->planeD = Vec3_Dot_0060D8E0(&triangle->normal, triangle->v0);
            ColTriangle_t_ComputeDominantAxis_004DE980(triangle);
        }
    }
    return count;
}

// Reads one archetype and adds it to the list of archetypes, unless it has no shapes at all.
// "grabledge" gets fixed shapes; what the file has for it is thrown away.
// @fn 0x004EA670 void(s0,s1)
extern "C" void LoadCollisionArchetype_004EA670(String_t* name, uint8_t** stream)
{
    ColArchetype_t* archetype = (ColArchetype_t*)Mem_Alloc_00580ED0(sizeof(ColArchetype_t));
    if (archetype) {
        archetype = ColArchetype_t_Constructor_007D8D10(archetype);
    }
    String_t_AssignString_005FDD40((String_t*)&archetype->name, name);

    if (String_t_Equals_005FDA80(name, "grabledge")) {
        MakeLedgeShapes(archetype);
        if (IsPedPose(name)) {
            ColCylinder_t cylinder;
            MakeFootCylinder(&cylinder, archetype);
            ColCylinderList_t* cylinders = NewCylinderList();
            ColCylinderList_t_Alloc_004DF0C0(cylinders, 1);
            CopyBounds_004E8A80(cylinders->cylinders, &cylinder);
            archetype->cylinders = cylinders;
        }
        PtrList_t_PushFront_00556F10(&g_CollisionArchetypes_00758650, archetype);
        SkipArchetype(stream);
        return;
    }

    StreamSphere sphereBuffer;
    StreamSphere bounds = *Stream_ReadSphere_004E95A0(&sphereBuffer, stream);
    ColSphere_t* boundSphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
    if (boundSphere) {
        boundSphere = ColSphere_t_CopyFrom_004D1050(boundSphere, &bounds);
    }
    archetype->boundSphere = boundSphere;

    ColBox_t* box = NewBox();
    Vec4Pair boxBuffer;
    const Vec4Pair* corners = Stream_ReadBox_004E95E0(&boxBuffer, stream);
    Whole(box->min) = corners->a;
    Whole(box->max) = corners->b;
    archetype->box = box;

    int32_t numSpheres = ReadSpheres(archetype, stream);
    int32_t numLines = ReadLines(archetype, stream);
    SkipBoxes(stream);
    int32_t numVertices = ReadVertices(archetype, stream);
    int32_t numTriangles = ReadTriangles(archetype, stream);
    if (numTriangles == 0 && numVertices == 0 && numLines == 0 && numSpheres == 0) {
        ColArchetype_t_Destructor_004D0CA0(archetype);
        Mem_Free_00580EF0(archetype);
        return;
    }

    if (IsPedPose(name)) {
        ColCylinder_t cylinder;
        MakeFootCylinder(&cylinder, archetype);
        ColCylinderList_t* cylinders = NewCylinderList();
        ColCylinderList_t_Alloc_004DF0C0(cylinders, 1);
        CopyCylinder(cylinders->cylinders, &cylinder);
        archetype->cylinders = cylinders;
    }
    PtrList_t_PushFront_00556F10(&g_CollisionArchetypes_00758650, archetype);
}
