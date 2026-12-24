// Collision basics: line segments, contact lists, an object's collision data (CColData)
// and the callbacks and filters of the line tests.
//
// A CColData has two sets of shapes: `archetype` is shared and in local space, `instance` is
// this object's own copy, transformed into the world by `matrix`.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CSphere_t.h"
#include "mh2/classes/CTypeData.h"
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
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/String_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const int32_t MAX_QUERY_RESULTS = 60;

enum {
    PED_CLASSES = 0x210,
    CLASS_100001 = 0x100001,  // skipped by queries unless g_IncludeClass100001 is set (?)
    ENTITY_MESH_COLLISION = 8,
    MATERIAL_IGNORED = 0x10,  // lines go through it
    HIT_SHAPE_SPHERE = 1,
};

// The instance's box, with the matrix that places it in the world.
struct OrientedBox {
    ColBox_t box;
    Matrix* matrix;
};
MH2_SIZE(OrientedBox, 0x24);

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};

extern "C" uint8_t vt_CColData_0065B750[];
extern "C" uint8_t vt_CCharColData_0065B760[];

// Contact lists
extern "C" uint32_t g_LineContactCount_0070513C;
extern "C" ColResult_t** g_SphereContacts_00705140;
extern "C" uint32_t g_SphereContactCount_00705144;
extern "C" uint32_t g_MeshContactCount_00705260;
extern "C" ColResult_t** g_QueryResults_00705268;
extern "C" int32_t g_QueryResultCount_0070526C;
extern "C" ColResult_t g_ScratchResultA_00706420;
extern "C" ColResult_t g_ScratchResultB_00706478;
extern "C" int32_t g_QueryId_00706510;

// Settings of the running query
extern "C" float g_ClosestDistance_00697084;
extern "C" int32_t g_TestMeshEntities_0069708C;
extern "C" int32_t g_TestShapeEntities_00697090;
extern "C" uint32_t g_SkippedClasses_00704F5C;
extern "C" int32_t g_IncludeClass100001_00704F64;
extern "C" float g_LowestPassFactor_00704FE4;
extern "C" uint32_t g_QueryMask_00704FE8;
extern "C" float g_PassFactorProduct_00704FEC;
extern "C" int32_t g_FilterByMaterial_00704FF0;

// Per material type
extern "C" uint8_t g_MaterialStopsFilteredLine_0066A7F8[];
extern "C" uint8_t g_MaterialSeeThrough_0066A840[];
extern "C" int16_t g_MaterialTypes_0077E918[];  // material id to material type

extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
extern "C" void Mem_Free_00580EF0(void* memory);
extern "C" void Vec3_Sub_0060D830(Vec3* out, const Vec3* a, const Vec3* b);
extern "C" float Vec3_LengthSquared_0060DA30(const Vec3* v);
extern "C" void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057DE70 al(s0,s1,s2)
extern "C" bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance);
extern "C" String_t* String_t_String_t_005FDA60(String_t* self);
extern "C" float Sub_005BC560(MaterialType_t* self);

// @abi 0x00415CF0 eax(ecx,s0,s1)
extern "C" ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
// @abi 0x004D60F0 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_FindEntityHit_004D60F0(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance, word_t a4);
// @abi 0x004D62E0 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_IsSightBlocked_004D62E0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes);
// @abi 0x004D6730 eax(ecx,s0)
extern "C" int32_t ColLine_t_TestLineClear_004D6730(ColLine_t* self, uint32_t mask);
// @abi 0x004D88E0 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitSphere_004D88E0(ColLine_t* line, ColSphere_t* sphere, ColResult_t* result, float* distance);
// @abi 0x004D7D00 eax(s0,s1)
extern "C" int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);

// @abi 0x004DBE70 void(ecx,s0,s1)
extern "C" void ColSphereList_t_Transform_004DBE70(ColSphereList_t* self, ColSphereList_t* source, Matrix* matrix);
// @abi 0x004DB170 void(ecx,s0,s1)
extern "C" void ColLineList_t_Transform_004DB170(ColLineList_t* self, ColLineList_t* source, Matrix* matrix);
// @abi 0x004DF320 void(ecx,s0,s1)
extern "C" void ColCylinderList_t_Transform_004DF320(ColCylinderList_t* self, ColCylinderList_t* source, Matrix* matrix);
// @abi 0x004DB5C0 void(ecx)
extern "C" void ColSphereList_t_SavePrevious_004DB5C0(ColSphereList_t* self);
// @abi 0x004DB600 void(ecx)
extern "C" void ColSphereList_t_RestorePrevious_004DB600(ColSphereList_t* self);
// @abi 0x004DF2E0 void(ecx)
extern "C" void ColCylinderList_t_RestorePrevious_004DF2E0(ColCylinderList_t* self);
// @abi 0x004DB640 eax(ecx,s0)
extern "C" ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DB280 eax(ecx)
extern "C" int32_t ColLineList_t_TestWorld_004DB280(ColLineList_t* self);
// @abi 0x004DB750 eax(ecx)
extern "C" int32_t ColSphereList_t_TestWorld_004DB750(ColSphereList_t* self);
// @abi 0x004DB2C0 eax(ecx,s0)
extern "C" int32_t ColLineList_t_TestEntities_004DB2C0(ColLineList_t* self, uint32_t mask);
// @abi 0x004DB790 eax(ecx,s0)
extern "C" int32_t ColSphereList_t_TestEntities_004DB790(ColSphereList_t* self, uint32_t mask);
// @abi 0x0042C173 void(ecx,s0)
extern "C" void ColSphereList_t_CollideEntity_0042C173(ColSphereList_t* self, CEntity* entity);

// @abi 0x004DADC0 void()
extern "C" void InitLineContacts_004DADC0();
// @abi 0x004DB440 void()
extern "C" void InitSphereContacts_004DB440();
// @abi 0x004DCB70 void()
extern "C" void InitMeshContacts_004DCB70();
// @abi 0x004DD760 void()
extern "C" void InitQueryResults_004DD760();
// @abi 0x004DAF40 void()
extern "C" void SortLineContacts_004DAF40();
// @abi 0x004DAFA0 void()
extern "C" void ClearLineContacts_004DAFA0();
// @abi 0x004DB490 void()
extern "C" void ClearSphereContacts_004DB490();
// @abi 0x004DCBC0 void()
extern "C" void ClearMeshContacts_004DCBC0();
// @abi 0x00434A82 eax()
extern "C" uint32_t GetSphereContactCount_00434A82();
// @abi 0x004DB590 eax()
extern "C" int32_t HasSphereContacts_004DB590();
extern "C" void ColResult_t_SetBlocked_004DEC20(ColResult_t* self);

// @abi 0x004D09A0 eax(ecx)
extern "C" ColArchetype_t* ColArchetype_t_CreateInstance_004D09A0(ColArchetype_t* self);
// @abi 0x004D0CA0 void(ecx)
extern "C" void ColArchetype_t_Destructor_004D0CA0(ColArchetype_t* self);
extern "C" void* CColData_Constructor_004D1170(CColData* self, word_t a1);
// @abi 0x004D11F0 void(ecx)
extern "C" void CColData_UpdateWorldBox_004D11F0(CColData* self);
extern "C" void CCharColData_Destructor_004D23D0(CCharColData* self);
// @abi 0x004D2430 eax(ecx)
extern "C" uint32_t CPedSpace_GetNearbyEntityCount_004D2430(CPedSpace* self);
// @abi 0x00618954 void()
extern "C" void _invalid_parameter_noinfo_00618954();

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline const Vec4& Whole(const Vec3& v)
{
    return *(const Vec4*)&v;
}

// Vec4 assignment of the original: one component after the other.
static inline void CopyVec4(Vec4& to, const Vec4& from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
    to.w = from.w;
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

// ---- ColLine_t ----

// Constructor: an empty line at the origin.
// @fn 0x00414A60 eax(ecx)
extern "C" ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};
    Whole(self->Start) = zero;
    Whole(self->End) = zero;
    Whole(self->Direction) = zero;
    Whole(self->Delta) = zero;
    self->Length = 0.0f;
    self->LengthSquared = 0.0f;
    return self;
}

// Works out delta, length and direction from the end points. A line without length keeps
// its old direction.
// @fn 0x00414CD0 void(ecx)
extern "C" void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self)
{
    Vec3_Sub_0060D830(&self->Delta, &self->End, &self->Start);
    float lengthSquared = Vec3_LengthSquared_0060DA30(&self->Delta);
    self->LengthSquared = lengthSquared;
    float length = (float)sqrt(lengthSquared);
    self->Length = length;
    if (length > 0.0f) {
        Vec3_Scale_0060D860(&self->Direction, &self->Delta, (float)(1.0 / length));
    }
}

// Is something between the two points? Peds do not count. `seeThrough` asks for a line of
// sight, which see-through materials do not block.
// @fn 0x00416420 eax(s0,s1,s2:b)
extern "C" int32_t IsLineBlocked_00416420(const Vec4* from, const Vec4* to, bool seeThrough)
{
    if (Vec4NearlyEqual_0057DE70(from, to, 0.00001f)) {
        return 0;
    }
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, from, to);
    if (seeThrough) {
        return ColLine_t_IsSightBlocked_004D62E0(&line, PED_CLASSES, 1, 1);
    }
    return ColLine_t_TestLineClear_004D6730(&line, PED_CLASSES);
}

// Finds the entity the line hits, starting from an empty result.
// @fn 0x0044EE70 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t CollisionLineTest_0044EE70(ColLine_t* line, uint32_t mask, ColResult_t* result, float* distance, word_t a4)
{
    ClearResult(result);
    return ColLine_t_FindEntityHit_004D60F0(line, mask, result, distance, a4);
}

// Assignment of a ColResult_t. The unused word at +0x4C is left alone.
// @fn 0x004945B0 eax(ecx,s0)
extern "C" ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other)
{
    Whole(self->point) = Whole(other->point);
    Whole(self->normal) = Whole(other->normal);
    self->queryShape = other->queryShape;
    self->queryShapeType = other->queryShapeType;
    self->hitShape = other->hitShape;
    self->hitShapeType = other->hitShapeType;
    self->entity = other->entity;
    self->hitKind = other->hitKind;
    self->distance = other->distance;
    self->noResponse = other->noResponse;
    self->worldSector = other->worldSector;
    self->triangleIndex = other->triangleIndex;
    self->worldAtomic = other->worldAtomic;
    self->blocked = other->blocked;
    return self;
}

// Assignment of a ColLine_t.
// @fn 0x00494630 eax(ecx,s0)
extern "C" ColLine_t* CopyStruct48_00494630(ColLine_t* self, const ColLine_t* other)
{
    CopyVec4(Whole(self->Start), Whole(other->Start));
    CopyVec4(Whole(self->End), Whole(other->End));
    CopyVec4(Whole(self->Delta), Whole(other->Delta));
    CopyVec4(Whole(self->Direction), Whole(other->Direction));
    self->Length = other->Length;
    self->LengthSquared = other->LengthSquared;
    return self;
}

// Assignment: takes centre and radius; the second centre starts out equal to the first.
// @fn 0x004A17C0 eax(ecx,s0)
extern "C" CSphere_t* CSphere_t_operatorAssign_004A17C0(CSphere_t* self, CSphere_t* other)
{
    float radius = other->radius;
    self->radius = radius;
    self->radiusSquared = radius * radius;
    Whole(self->centre) = Whole(other->centre);
    Whole(self->centreCopy) = Whole(self->centre);
    return self;
}

// ---- ColArchetype_t ----

// Constructor: no shapes, empty name.
// @fn 0x007D8D10 eax(ecx)
extern "C" ColArchetype_t* ColArchetype_t_Constructor_007D8D10(ColArchetype_t* self)
{
    self->boundSphere = nullptr;
    self->box = nullptr;
    self->orientedBox = nullptr;
    self->spheres = nullptr;
    self->mesh = nullptr;
    self->lines = nullptr;
    self->cylinders = nullptr;
    String_t_String_t_005FDA60((String_t*)&self->name);
    AT(int32_t, self->unk_24, 0) = 0;
    return self;
}

// ---- CColData ----

// Moves the instance's spheres to the current matrix. Returns whether there are any.
// @fn 0x007D8D50 eax(ecx)
extern "C" int32_t CColData_TransformSpheres_007D8D50(CColData* self)
{
    ColSphereList_t* spheres = self->instance->spheres;
    if (!spheres) {
        return 0;
    }
    ColSphereList_t_Transform_004DBE70(spheres, self->archetype->spheres, self->matrix);
    return 1;
}

// Sets the matrix that places the shapes in the world.
// @fn 0x004D0DF0 void(ecx,s0)
extern "C" void CColData_SetMatrix_004D0DF0(CColData* self, Matrix* matrix)
{
    self->matrix = matrix;
    OrientedBox* box = (OrientedBox*)self->instance->orientedBox;
    if (box) {
        box->matrix = matrix;
    }
}

// Allocates the contact and query result lists; called when a level loads.
// @fn 0x004D0E10 void()
extern "C" void InitContactPools_004D0E10()
{
    InitLineContacts_004DADC0();
    InitSphereContacts_004DB440();
    InitMeshContacts_004DCB70();
    InitQueryResults_004DD760();
    ClearResult(&g_ScratchResultA_00706420);
    ClearResult(&g_ScratchResultB_00706478);
}

// Sorts the line and the sphere contacts, nearest first.
// @fn 0x004D0E50 void()
extern "C" void SortContacts_004D0E50()
{
    SortLineContacts_004DAF40();

    // insertion sort of the sphere contacts
    for (uint32_t i = 1; i < g_SphereContactCount_00705144; i++) {
        ColResult_t* contact = g_SphereContacts_00705140[i];
        uint32_t slot = i;
        while (slot != 0) {
            ColResult_t* previous = g_SphereContacts_00705140[slot - 1];
            if (contact->distance > previous->distance) {
                break;
            }
            g_SphereContacts_00705140[slot] = previous;
            slot--;
        }
        g_SphereContacts_00705140[slot] = contact;
    }
}

// Empties the three contact lists.
// @fn 0x004D0E60 void()
extern "C" void ClearContacts_004D0E60()
{
    ClearLineContacts_004DAFA0();
    ClearSphereContacts_004DB490();
    ClearMeshContacts_004DCBC0();
}

// @fn 0x004D0E70 eax()
extern "C" int32_t HasAnyContacts_004D0E70()
{
    GetSphereContactCount_00434A82();  // result unused in the original too
    uint32_t others = g_LineContactCount_0070513C + g_MeshContactCount_00705260;
    return GetSphereContactCount_00434A82() + others != 0;
}

// Sets the shared shapes and makes this object's own copy of them.
// @fn 0x007D8DA0 void(ecx,s0)
extern "C" void CColData_SetArchetype_007D8DA0(CColData* self, ColArchetype_t* archetype)
{
    self->archetype = archetype;
    self->instance = ColArchetype_t_CreateInstance_004D09A0(archetype);
}

// Moves the instance's cylinders to the current matrix. Returns whether there are any.
// @fn 0x004D0EC0 eax(ecx)
extern "C" int32_t CColData_TransformCylinders_004D0EC0(CColData* self)
{
    ColCylinderList_t* cylinders = self->instance->cylinders;
    if (!cylinders) {
        return 0;
    }
    ColCylinderList_t_Transform_004DF320(cylinders, self->archetype->cylinders, self->matrix);
    return 1;
}

// Do the lines (if asked for) or the spheres touch the world?
// @fn 0x007D8DD0 eax(ecx,s0:b)
extern "C" int32_t CColData_OverlapsWorld_007D8DD0(CColData* self, bool testLines)
{
    ColLineList_t* lines = self->instance->lines;
    if (lines && testLines && ColLineList_t_TestWorld_004DB280(lines)) {
        return 1;
    }
    ColSphereList_t* spheres = self->instance->spheres;
    if (spheres && ColSphereList_t_TestWorld_004DB750(spheres)) {
        return 1;
    }
    return 0;
}

// Do the lines or the spheres touch an entity? `mask` holds the classes to leave out.
// @fn 0x007D8E30 eax(ecx,s0)
extern "C" int32_t CColData_OverlapsEntities_007D8E30(CColData* self, uint32_t mask)
{
    if (self->ignoreEntities) {
        mask = ~(uint32_t)PED_CLASSES;
    }
    ColLineList_t* lines = self->instance->lines;
    if (lines && ColLineList_t_TestEntities_004DB2C0(lines, mask)) {
        return 1;
    }
    ColSphereList_t* spheres = self->instance->spheres;
    if (spheres && ColSphereList_t_TestEntities_004DB790(spheres, mask)) {
        return 1;
    }
    return 0;
}

// Does the object touch the world or an entity? A mask of 0 leaves the entities out.
// @fn 0x004CC1E0 eax(ecx,s0,s1:b)
extern "C" int32_t CColData_OverlapsAnything_004CC1E0(CColData* self, uint32_t mask, bool testLines)
{
    if (self->ignoreEntities) {
        mask = ~(uint32_t)PED_CLASSES;
    }
    if (CColData_OverlapsWorld_007D8DD0(self, testLines)) {
        return 1;
    }
    if (mask != 0 && CColData_OverlapsEntities_007D8E30(self, mask)) {
        return 1;
    }
    return 0;
}

// Marks the instance's shapes as not yet transformed.
// @fn 0x004D0FF0 void(ecx)
extern "C" void CColData_InvalidateTransforms_004D0FF0(CColData* self)
{
    if (!self->instance) {
        return;
    }
    if (self->instance->spheres) {
        self->instance->spheres->transformed = 0;
    }
    if (self->instance->mesh) {
        self->instance->mesh->transformed = 0;
    }
    if (self->instance->lines) {
        self->instance->lines->transformed = 0;
    }
    if (self->instance->cylinders) {
        self->instance->cylinders->transformed = 0;
    }
}

// Starts a new query id, so entities marked to be ignored (their queryId equals it) count again.
// @fn 0x004D1030 void()
extern "C" void PopIgnoreEntity_004D1030()
{
    g_QueryId_00706510 += 1;
}

// Copy constructor: takes centre and radius; the previous centre starts out equal to the centre.
// @fn 0x004D1050 eax(ecx,s0)
extern "C" ColSphere_t* ColSphere_t_CopyFrom_004D1050(ColSphere_t* self, ColSphere_t* other)
{
    Whole(self->prevCentre) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    float radius = other->radius;
    self->radius = radius;
    self->radiusSq = radius * radius;
    CopyVec4(Whole(self->centre), Whole(other->centre));
    Whole(self->prevCentre) = Whole(self->centre);
    return self;
}

// Gives the instance the local box together with the matrix, creating it on first use.
// Returns whether the object has a box.
// @fn 0x004D10D0 eax(ecx)
extern "C" int32_t CColData_UpdateOrientedBox_004D10D0(CColData* self)
{
    if (!self->instance->box) {
        return 0;
    }
    if (!self->instance->orientedBox) {
        OrientedBox* created = (OrientedBox*)Mem_Alloc_00580ED0(sizeof(OrientedBox));
        if (created) {
            // inside out: an empty box
            Whole(created->box.min) = Vec4{1.0f, 1.0f, 1.0f, 0.0f};
            Whole(created->box.max) = Vec4{-1.0f, -1.0f, -1.0f, 0.0f};
        }
        self->instance->orientedBox = (ColBox_t*)created;
    }
    ColBox_t* source = self->archetype->box;
    OrientedBox* oriented = (OrientedBox*)self->instance->orientedBox;
    Matrix* matrix = self->matrix;
    CopyVec4(Whole(oriented->box.min), Whole(source->min));
    CopyVec4(Whole(oriented->box.max), Whole(source->max));
    oriented->matrix = matrix;
    return 1;
}

// Destructor: frees the instance. The archetype is shared and stays.
// @fn 0x004D11C0 void(ecx)
extern "C" void CColData_Destructor_004D11C0(CColData* self)
{
    ColArchetype_t* instance = self->instance;
    self->vtable = (void**)vt_CColData_0065B750;
    if (instance) {
        ColArchetype_t_Destructor_004D0CA0(instance);
        Mem_Free_00580EF0(instance);
    }
    self->instance = nullptr;
}

// Moves the bounding sphere and both boxes to the current matrix.
static inline void UpdateBounds(CColData* self)
{
    ColSphere_t* local = self->archetype->boundSphere;
    ColSphere_t* world = self->instance->boundSphere;
    Vec3_TransformBy_00580410(&Whole(world->centre), &Whole(local->centre), self->matrix);
    world->radius = local->radius;
    CColData_UpdateWorldBox_004D11F0(self);
    CColData_UpdateOrientedBox_004D10D0(self);
}

static inline void TransformLines(CColData* self)
{
    ColLineList_t* lines = self->instance->lines;
    if (lines) {
        ColLineList_t_Transform_004DB170(lines, self->archetype->lines, self->matrix);
    }
}

// Moves all shapes to the current matrix. Returns whether there are cylinders.
// @fn 0x004D1FE0 eax(ecx)
extern "C" int32_t CColData_UpdateFromMatrix_004D1FE0(CColData* self)
{
    CColData_InvalidateTransforms_004D0FF0(self);
    UpdateBounds(self);
    ColSphereList_t* spheres = self->instance->spheres;
    if (spheres) {
        ColSphereList_t_Transform_004DBE70(spheres, self->archetype->spheres, self->matrix);
    }
    TransformLines(self);
    return CColData_TransformCylinders_004D0EC0(self);
}

// Virtual: a new CColData with the same shapes.
// The original marks the source as not transformed, not the copy, and does not survive a
// failed allocation.
// @fn 0x004D2370 eax(ecx,s0)
extern "C" CColData* CColData_Clone_004D2370(CColData* self, word_t a1)
{
    CColData* copy = (CColData*)Mem_Alloc_00580ED0(sizeof(CColData));
    if (copy) {
        copy = (CColData*)CColData_Constructor_004D1170(copy, a1);
    }
    CColData_SetArchetype_007D8DA0(copy, self->archetype);
    CColData_InvalidateTransforms_004D0FF0(self);
    return copy;
}

// ---- CCharColData ----

// Constructor.
// @fn 0x0042EAD0 eax(ecx,s0)
extern "C" CCharColData* CCharColData_Constructor_0042EAD0(CCharColData* self, word_t a1)
{
    CColData_Constructor_004D1170(self, a1);
    self->vtable = (void**)vt_CCharColData_0065B760;
    self->owner = nullptr;
    return self;
}

// Virtual: a new CCharColData with the same shapes and no owner.
// @fn 0x004D23E0 eax(ecx,s0)
extern "C" CCharColData* CCharColData_Clone_004D23E0(CCharColData* self, word_t a1)
{
    CCharColData* copy = (CCharColData*)Mem_Alloc_00580ED0(sizeof(CCharColData));
    if (copy) {
        copy = CCharColData_Constructor_0042EAD0(copy, a1);
    }
    CColData_SetArchetype_007D8DA0(copy, self->archetype);
    return copy;
}

// Collides the spheres with the entities near the owner that use simple shapes, not a mesh.
// Peds are left out. Returns whether there are sphere contacts.
// @fn 0x004D26E0 eax(ecx)
extern "C" int32_t CCharColData_CollideUnlockedEntities_004D26E0(CCharColData* self)
{
    CPedSpace* space = AT(CPedSpace*, self->owner, 0xF58);  // CAutoPed::pedSpace
    g_SkippedClasses_00704F5C = self->ignoreEntities ? ~(uint32_t)PED_CLASSES : 0x8007000;

    for (uint32_t i = 0; i < CPedSpace_GetNearbyEntityCount_004D2430(space); i++) {
        CEntity** entities = (CEntity**)space->entitiesBegin;
        if (!entities || i >= (uint32_t)((CEntity**)space->entitiesEnd - entities)) {
            _invalid_parameter_noinfo_00618954();  // checked vector access
        }
        CEntity* entity = ((CEntity**)space->entitiesBegin)[i];
        if (!entity) {
            continue;
        }
        if (((CTypeData*)entity->typeData)->collisionMask & (g_SkippedClasses_00704F5C | PED_CLASSES)) {
            continue;
        }
        if (!g_IncludeClass100001_00704F64 && entity->classFlags == CLASS_100001) {
            continue;
        }
        if (entity->flags & ENTITY_MESH_COLLISION) {
            continue;
        }
        ColSphereList_t_CollideEntity_0042C173(self->instance->spheres, entity);
    }
    return HasSphereContacts_004DB590();
}

// Remembers where the object, its spheres and its cylinders are now.
// @fn 0x004D2FB0 void(ecx)
extern "C" void CColData_SavePreviousPosition_004D2FB0(CColData* self)
{
    CopyVec4(Whole(self->prevPosition), *(const Vec4*)self->matrix->m[3]);
    if (self->instance->spheres) {
        ColSphereList_t_SavePrevious_004DB5C0(self->instance->spheres);
    }
    ColCylinderList_t* cylinders = self->instance->cylinders;
    if (cylinders) {
        for (uint32_t i = 0; i < cylinders->count; i++) {
            ColCylinder_t* cylinder = &cylinders->cylinders[i];
            CopyVec4(Whole(cylinder->prevCentre), Whole(cylinder->centre));
        }
    }
}

// Puts spheres and cylinders back to the remembered place and updates the rest from the matrix.
// @fn 0x004D3000 eax(ecx)
extern "C" int32_t CColData_RestorePreviousPosition_004D3000(CColData* self)
{
    if (self->instance->spheres) {
        ColSphereList_t_RestorePrevious_004DB600(self->instance->spheres);
    }
    if (self->instance->cylinders) {
        ColCylinderList_t_RestorePrevious_004DF2E0(self->instance->cylinders);
    }
    UpdateBounds(self);
    TransformLines(self);
    return CColData_TransformCylinders_004D0EC0(self);
}

// Virtual: destructor, and frees the object if bit 0 of `flags` is set.
// @fn 0x004D3080 eax(ecx,s0:b)
extern "C" CColData* CColData_DeletingDtor_004D3080(CColData* self, uint8_t flags)
{
    CColData_Destructor_004D11C0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// Virtual: destructor, and frees the object if bit 0 of `flags` is set.
// @fn 0x004D31B0 eax(ecx,s0:b)
extern "C" CCharColData* CCharColData_DeletingDtor_004D31B0(CCharColData* self, uint8_t flags)
{
    CCharColData_Destructor_004D23D0(self);
    if (flags & 1) {
        Mem_Free_00580EF0(self);
    }
    return self;
}

// ---- Line queries ----

// Does the running line query look at this entity at all?
// @fn 0x004D47B0 eax(s0)
extern "C" int32_t EntityPassesQueryFilter_004D47B0(CEntity* entity)
{
    CTypeData* typeData = (CTypeData*)entity->typeData;
    if (typeData->collisionMask & g_QueryMask_00704FE8) {
        return 0;
    }
    if (!g_IncludeClass100001_00704F64 && entity->classFlags == CLASS_100001) {
        return 0;
    }
    if (entity->flags & ENTITY_MESH_COLLISION) {
        return g_TestMeshEntities_0069708C != 0;
    }
    if (!g_TestShapeEntities_00697090) {
        return 0;
    }
    if (g_FilterByMaterial_00704FF0) {
        // The original also checks the address of the table entry for null, which it never is.
        int16_t materialType = g_MaterialTypes_0077E918[typeData->material];
        if (!g_MaterialStopsFilteredLine_0066A7F8[materialType]) {
            return 0;
        }
    }
    return 1;
}

// Tests the line against each sphere; `result` and `distance` keep the nearest
// hit (Line_HitSphere only accepts one nearer than `*distance`). Returns whether there was one.
// @fn 0x004D4820 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitSphereListClosest_004D4820(ColLine_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance)
{
    int32_t hit = 0;
    for (uint32_t i = 0; i < spheres->count; i++) {
        ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(spheres, i);
        if (Line_HitSphere_004D88E0(self, sphere, result, distance)) {
            hit = 1;
            result->hitShape = ColSphereList_t_GetSphere_004DB640(spheres, i);
            result->hitShapeType = HIT_SHAPE_SPHERE;
        }
    }
    return hit;
}

// Does the line touch any of the spheres?
// @fn 0x004D4890 eax(ecx,s0)
extern "C" int32_t ColLine_t_TestSphereList_004D4890(ColLine_t* self, ColSphereList_t* spheres)
{
    for (uint32_t i = 0; i < spheres->count; i++) {
        if (Line_TestSphere_004D7D00(self, ColSphereList_t_GetSphere_004DB640(spheres, i))) {
            return 1;
        }
    }
    return 0;
}

// The LineWorldCb functions are called for each world triangle a line hits; they return
// false to stop the search.

// Stops at the first triangle that blocks the line and sets `*blocked`.
// @fn 0x004D48E0 al(s0,s1,s2)
extern "C" bool LineWorldCb_TestSolid_004D48E0(ColLine_t* line, ColTriHit_t* hit, int32_t* blocked)
{
    (void)line;
    const int16_t* material = (const int16_t*)hit->material;
    if (material && *material == MATERIAL_IGNORED) {
        return true;
    }
    if (g_FilterByMaterial_00704FF0 && material && !g_MaterialStopsFilteredLine_0066A7F8[*material]) {
        return true;
    }
    *blocked = 1;
    return false;
}

// Line of sight: stops at the first triangle nearer than the closest hit so far whose material
// cannot be seen through, and sets `*blocked`.
// @fn 0x004D4920 al(s0,s1,s2)
extern "C" bool LineWorldCb_Closest_004D4920(ColLine_t* line, ColTriHit_t* hit, int32_t* blocked)
{
    (void)line;
    if (!(g_ClosestDistance_00697084 > hit->distance)) {
        return true;
    }
    const int16_t* material = (const int16_t*)hit->material;
    if (material && (*material == MATERIAL_IGNORED || g_MaterialSeeThrough_0066A840[*material])) {
        return true;
    }
    g_ClosestDistance_00697084 = hit->distance;
    *blocked = 1;
    return false;
}

// Adds a "blocked" result for a line that leaves the loaded part of the world.
// Returns false if the result list is full.
// @fn 0x004D4A30 al()
extern "C" bool AddWorldHitStub_004D4A30()
{
    if (g_QueryResultCount_0070526C == MAX_QUERY_RESULTS) {
        return false;
    }
    ColResult_t_SetBlocked_004DEC20(g_QueryResults_00705268[g_QueryResultCount_0070526C]);
    g_QueryResultCount_0070526C += 1;
    return true;
}

// For sound occlusion: adds every triangle hit to the result list and gathers how much gets
// through the materials.
// A material with a factor of 1 or more does not count as a hit. Stops when the list is full.
// @fn 0x004D4A60 al(s0,s1,s2)
extern "C" bool LineWorldCb_All_004D4A60(ColLine_t* line, ColTriHit_t* hit, void* userData)
{
    (void)line;
    (void)userData;
    if (g_QueryResultCount_0070526C == MAX_QUERY_RESULTS) {
        return false;
    }
    ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
    // For world hits the entity field points to the triangle.
    result->entity = (CEntity*)hit->point;
    result->worldSector = hit->sector;
    result->worldAtomic = hit->world;
    result->triangleIndex = ((const WorldTriangle*)result->entity)->index;

    float passFactor = Sub_005BC560((MaterialType_t*)hit->material);
    g_PassFactorProduct_00704FEC = passFactor * g_PassFactorProduct_00704FEC;
    if (passFactor >= 1.0f) {
        return true;
    }
    if (g_LowestPassFactor_00704FE4 > passFactor) {
        g_LowestPassFactor_00704FE4 = passFactor;
    }
    g_QueryResultCount_0070526C += 1;
    return true;
}
