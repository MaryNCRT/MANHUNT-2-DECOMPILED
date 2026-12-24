// Collision data of objects and characters: making, freeing and placing the shapes of a
// CColData, colliding them with the world and the entities nearby, and the line tests
// against meshes, entities and world sectors.
//
// A CColData has two sets of shapes: `archetype` is shared and in local space, `instance` is
// this object's own copy, transformed into the world by `matrix`.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CCharColData.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CTypeData.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColCylinderList_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/MaterialType_t.h"
#include "mh2/classes/SearchSphere_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/StreamedLevelSectorManager.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/World_t.h"
#include "mh2/classes/cAudioManager.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const int32_t MAX_QUERY_RESULTS = 60;

enum : uint32_t {
    PED_CLASSES = 0x210,
    DEFAULT_SKIPPED_CLASSES = 0x8007000,
    NO_STANDING_ROOM_CLASSES = 0x4040000,  // also skipped by the standing room check (?)
    CLASS_100001 = 0x100001,               // skipped by queries unless g_IncludeClass100001 is set (?)
    CLASS_HUNTER = 0x1F,
    CLASS_PLAYER = 0x20F,
    ENTITY_MESH_COLLISION = 8,
};

enum {
    MATERIAL_IGNORED = 0x10,  // lines go through it
    SHAPE_TRIANGLE = 2,
    SHAPE_LINE = 6,
    SHAPE_IGNORED = 0xC,
    HIT_KIND_ENTITY = 8,
    HIT_KIND_WORLD = 10,
    SECTOR_READY = 4,
    CLEARED_SECTORS = 64,
};

// The triangle a world callback is given; ColTriHit_t::point points to it.
struct WorldTriangle {
    Vec4 plane;
    int32_t index;
    Vec3* vertices[3];
};

// Contact and result lists: arrays of pointers to preallocated results, and how many are in use
extern "C" ColResult_t** g_LineContacts_00705138;
extern "C" uint32_t g_LineContactCount_0070513C;
extern "C" ColResult_t** g_SphereContacts_00705140;
extern "C" uint32_t g_SphereContactCount_00705144;
extern "C" ColResult_t** g_MeshContacts_0070525C;
extern "C" uint32_t g_MeshContactCount_00705260;
extern "C" ColResult_t** g_QueryResults_00705268;
extern "C" int32_t g_QueryResultCount_0070526C;
extern "C" ColResult_t g_ScratchResultA_00706420;  // the cylinder functions leave their hit here

// Settings and gathered values of the running query
extern "C" uint32_t g_SkippedClasses_00704F5C;
extern "C" int32_t g_IncludeClass100001_00704F64;
extern "C" float g_LowestPassFactor_00704FE4;
extern "C" float g_PassFactorProduct_00704FEC;
extern "C" int32_t g_FilterByMaterial_00704FF0;
extern "C" uint8_t g_MaterialStopsFilteredLine_0066A7F8[];  // per material type

// Function statics with their "already constructed" bits
extern "C" SearchSphere_t g_StandingRoomSphere_00704F68;
extern "C" Vec4 g_StandingRoomOrigin_00704F90;
extern "C" uint32_t g_StandingRoomInit_00704FA0;
extern "C" ColResult_t g_SectorBoxResult_00705040;
extern "C" uint32_t g_SectorBoxResultInit_00705094;

// World streaming
extern "C" StreamedLevelSector* g_CollectedSectors_00705270[];
extern "C" int32_t g_CollectedSectorCount_00706370;
extern "C" bool g_IsLevelStreamed_00789461;
extern "C" StreamedLevelSectorManager* g_SectorManager_00789464;
extern "C" StreamedLevelSector* g_LevelSector_00789468;  // the only sector when not streaming

extern "C" cAudioManager g_AudioManager_006EE908;

extern "C" void* Mem_Alloc_00580ED0(uint32_t size);
extern "C" void Mem_Free_00580EF0(void* memory);
extern "C" bool String_t_Equals_005FDA80(String_t* self, const char* other);
extern "C" void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x00618954 void()
extern "C" void _invalid_parameter_noinfo_00618954();

extern "C" void Vec3_Add_0060D800(void* out, const void* a, const void* b);
extern "C" void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
extern "C" void Vec3_Scale_0060D860(void* out, const void* a, float scale);
extern "C" void Vec3_Negate_0060D8C0(void* out, const void* v);
extern "C" float Vec3_Length_0060DA40(const void* v);
extern "C" float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other);
extern "C" void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057F450 void(ecx,s0,s1:b)
extern "C" void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);

// @abi 0x007D8D10 eax(ecx)
extern "C" ColArchetype_t* ColArchetype_t_Constructor_007D8D10(ColArchetype_t* self);
extern "C" void ColArchetype_t_SetLines_004D0990(ColArchetype_t* self, ColLineList_t* lines);
extern "C" ColSphereList_t* ColSphereList_t_CloneEmpty_004DBE00(ColSphereList_t* self);
extern "C" ColLineList_t* ColLineList_t_CloneEmpty_004DB140(ColLineList_t* self);
extern "C" ColCylinderList_t* ColCylinderList_t_CloneEmpty_004DF240(ColCylinderList_t* self);
// @abi 0x004DD520 eax(ecx)
extern "C" ColMesh_t* ColMesh_t_Clone_004DD520(ColMesh_t* self);
// Both return `size`, the extent of the box around the shapes.
// @abi 0x004DC890 eax(ecx,s0,s1,s2)
extern "C" Vec4* ColSphereList_t_GetBounds_004DC890(ColSphereList_t* self, Vec4* size, Vec4* min, Vec4* max);
// @abi 0x004DD3B0 eax(ecx,s0)
extern "C" Vec4* ColMesh_t_ComputeCentre_004DD3B0(ColMesh_t* self, Vec4* size);

extern "C" void ColSphereList_t_Transform_004DBE70(ColSphereList_t* self, ColSphereList_t* source, Matrix* matrix);
extern "C" void ColLineList_t_Transform_004DB170(ColLineList_t* self, ColLineList_t* source, Matrix* matrix);
extern "C" void ColMesh_t_Transform_004DCF30(ColMesh_t* self, ColMesh_t* source, Matrix* matrix);
extern "C" void ColMesh_t_RebuildTriangles_004DCEA0(ColMesh_t* self);
extern "C" int32_t CColData_TransformCylinders_004D0EC0(CColData* self);
extern "C" void CColData_SavePreviousPosition_004D2FB0(CColData* self);
extern "C" void CColData_InvalidateTransforms_004D0FF0(CColData* self);
// @abi 0x004D1700 void(ecx)
extern "C" void CColData_ComputeLocalBox_004D1700(CColData* self);

extern "C" void ClearContacts_004D0E60();
extern "C" void SortContacts_004D0E50();
extern "C" void SortMeshContacts_004DCC40();
extern "C" void ClearQueryResults_004DD7B0();
extern "C" void MarkIgnoreEntity_004D1040(CEntity* entity);
extern "C" void PopIgnoreEntity_004D1030();
extern "C" void IncLineContactCount_004DB040();
extern "C" int32_t HasLineContacts_004DB030();
extern "C" int32_t HasSphereContacts_004DB590();
// @abi 0x004DEB10 eax(ecx)
extern "C" void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

extern "C" uint32_t CPedSpace_GetNearbyEntityCount_004D2430(CPedSpace* self);
extern "C" uint32_t CPedSpace_GetNearbyPedCount_004D2450(CPedSpace* self);
// Getter of the word at +0x38, which the linker merged with AiGoal_t's; for a CColData that
// is ignoreEntities.
// @abi 0x0046BAC0 eax(ecx)
extern "C" int32_t AiGoal_t_GetType_0046BAC0(void* self);

extern "C" int32_t ColLineList_t_Collide_004DB1F0(ColLineList_t* self, uint32_t mask);
extern "C" int32_t ColLineList_t_CollideWorld_004DB050(ColLineList_t* self);
// @abi 0x004DB020 eax(ecx,s0)
extern "C" ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
extern "C" int32_t ColCylinderList_t_HitWorld_004DF370(ColCylinderList_t* self);
extern "C" int32_t ColCylinderList_t_HitEntity_004DF3A0(ColCylinderList_t* self, CEntity* entity);
extern "C" int32_t ColSphereList_t_Collide_004DCB40(ColSphereList_t* self, uint32_t skipClasses, ColSphere_t* bounds);
// @abi 0x004DCA50 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColSphereList_t_CollideEntities_004DCA50(ColSphereList_t* self, uint32_t skipClasses, int32_t testMeshes, int32_t testShapes, ColSphere_t* bounds);
// @abi 0x004DB650 eax(ecx)
extern "C" int32_t ColSphereList_t_CollideWorld_004DB650(ColSphereList_t* self);
// @abi 0x0042C173 void(ecx,s0)
extern "C" void ColSphereList_t_CollideEntity_0042C173(ColSphereList_t* self, CEntity* entity);
// @abi 0x004DB800 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphereList_t_CollideSphereList_004DB800(ColSphereList_t* self, ColSphereList_t* other, ColResult_t* result, float* distance);
// @abi 0x004DB940 eax(ecx,s0,s1,s2)
extern "C" int32_t ColSphereList_t_CollideCylinderList_004DB940(ColSphereList_t* self, ColCylinderList_t* cylinders, ColResult_t* result, float* distance);
// @abi 0x004DD690 eax(ecx,s0,s1,s2)
extern "C" int32_t ColMesh_t_CollideEntities_004DD690(ColMesh_t* self, uint32_t skipClasses, ColSphere_t* bounds, Matrix* matrix);
extern "C" int32_t ColSphere_t_HitSphereList_004DD940(ColSphere_t* self, ColSphereList_t* spheres, ColResult_t* result, float* distance);
extern "C" SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);

extern "C" ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00415CF0 eax(ecx,s0,s1)
extern "C" ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec4* start, const Vec4* end);
extern "C" void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
extern "C" int32_t ColLine_t_TestSphereList_004D4890(ColLine_t* self, ColSphereList_t* spheres);
// @abi 0x004D4E80 eax(ecx,s0,s1,s2)
extern "C" int32_t ColLine_t_HitEntityClosest_004D4E80(ColLine_t* self, CEntity* entity, ColResult_t* result, float* distance);
// @abi 0x004D7D00 eax(s0,s1)
extern "C" int32_t Line_TestSphere_004D7D00(ColLine_t* line, ColSphere_t* sphere);
// @abi 0x004D89C0 eax(s0,s1)
extern "C" int32_t Line_TestTriangle_004D89C0(ColLine_t* line, ColTriangle_t* triangle);
// @abi 0x004D8D40 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitTriangle_004D8D40(ColLine_t* line, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x004D7E60 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitBox_004D7E60(ColLine_t* line, const ColBox_t* box, ColResult_t* result, float* distance);
extern "C" int32_t Box_ContainsPoint_004D6920(const Vec3* point, const ColBox_t* box, ColResult_t* result, float* distance);

extern "C" uint8_t Sub_005BC590(MaterialType_t* self);
extern "C" bool Line_ForAllWorldTriangles_0060ED90(World_t* world, StreamedLevelSector* levelSector, ColLine_t* line, void* callback, void* userData);
extern "C" bool LineWorldCb_All_004D4A60(ColLine_t* line, ColTriHit_t* hit, void* userData);
extern "C" StreamedLevelSector* StreamedLevelSectorManager_GetSectorAtPoint_00585B90(StreamedLevelSectorManager* self, const Vec3* point);

// Destructors of the function statics, registered with atexit
extern "C" void Sub_00635B80();
extern "C" void Sub_00635B90();
extern "C" void Sub_00635BF0();

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

// Frees what `new T[count]` made: the count sits in the four bytes before the elements.
static inline void DeleteArray(void* elements)
{
    if (elements) {
        Mem_Free_00580EF0((uint8_t*)elements - 4);
    }
}

static inline void DeleteSpheres(ColSphereList_t* list)
{
    void* buffer = AT(void*, list, 0x10);
    if (buffer) {
        Mem_Free_00580EF0(buffer);
    }
    DeleteArray(list->spheres);
    Mem_Free_00580EF0(list);
}

static inline void DeleteMesh(ColMesh_t* mesh)
{
    DeleteArray(mesh->triangles);
    DeleteArray(mesh->vertices);
    Mem_Free_00580EF0(mesh->indices);
    Mem_Free_00580EF0(mesh);
}

static inline void DeleteLines(ColLineList_t* list)
{
    DeleteArray(list->lines);
    Mem_Free_00580EF0(list);
}

static inline void DeleteCylinders(ColCylinderList_t* list)
{
    DeleteArray(list->cylinders);
    Mem_Free_00580EF0(list);
}

// ---- ColArchetype_t ----

// Makes the world-space copy of the shapes: the boxes and bounding radius are copied, the lists
// only get the same size. The mesh is left out; it is cloned when it is first needed.
// @fn 0x004D09A0 eax(ecx)
extern "C" ColArchetype_t* ColArchetype_t_CreateInstance_004D09A0(ColArchetype_t* self)
{
    ColArchetype_t* instance = (ColArchetype_t*)Mem_Alloc_00580ED0(sizeof(ColArchetype_t));
    if (instance) {
        instance = ColArchetype_t_Constructor_007D8D10(instance);
    }

    if (self->box) {
        ColBox_t* box = (ColBox_t*)Mem_Alloc_00580ED0(sizeof(ColBox_t));
        if (box) {
            // inside out: an empty box
            Whole(box->min) = Vec4{1.0f, 1.0f, 1.0f, 0.0f};
            Whole(box->max) = Vec4{-1.0f, -1.0f, -1.0f, 0.0f};
        }
        instance->box = box;
        Whole(box->max) = Whole(self->box->max);
        Whole(instance->box->min) = Whole(self->box->min);
    }

    if (self->boundSphere) {
        ColSphere_t* sphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
        if (sphere) {
            *sphere = ColSphere_t{};
        }
        instance->boundSphere = sphere;
        float radius = self->boundSphere->radius;
        sphere->radius = radius;
        sphere->radiusSq = radius * radius;
    }

    if (self->spheres) {
        instance->spheres = ColSphereList_t_CloneEmpty_004DBE00(self->spheres);
    }
    if (self->lines) {
        instance->lines = ColLineList_t_CloneEmpty_004DB140(self->lines);
    }
    if (self->cylinders) {
        instance->cylinders = ColCylinderList_t_CloneEmpty_004DF240(self->cylinders);
    }
    AT(int32_t, instance, 0x24) = AT(int32_t, self, 0x24);
    return instance;
}

// Works out the bounds from the spheres (into the bounding sphere) or else from the mesh (into
// the box). Returns `size`, the extent of the shapes; zero if there are none.
// The "grenade" keeps the centre it had and gets a sphere four times as big.
// @fn 0x004D0AD0 eax(ecx,s0)
extern "C" Vec4* ColArchetype_t_ComputeBoundingSphere_004D0AD0(ColArchetype_t* self, Vec4* size)
{
    Vec4 extent = {0.0f, 0.0f, 0.0f, 0.0f};
    if (self->spheres) {
        Vec4 min = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 max = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 bounds;
        extent = *ColSphereList_t_GetBounds_004DC890(self->spheres, &bounds, &min, &max);
        float radius = (float)(Vec3_Length_0060DA40(&extent) * 0.5);
        if (String_t_Equals_005FDA80((String_t*)&self->name, "grenade")) {
            radius = (float)(radius * 4.0);
        } else {
            Vec4 half = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Scale_0060D860(&half, &extent, 0.5f);
            Vec4 centre = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Add_0060D800(&centre, &min, &half);
            Whole(self->boundSphere->centre) = centre;
        }
        ColSphere_t* sphere = self->boundSphere;
        sphere->radius = radius;
        sphere->radiusSq = radius * radius;
    } else if (self->mesh) {
        // The box runs from the origin to the extent, not from the real minimum.
        Vec4 bounds;
        extent = *ColMesh_t_ComputeCentre_004DD3B0(self->mesh, &bounds);
        ColBox_t* box = self->box;
        Whole(box->min) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        Whole(box->max) = extent;
    }
    *size = extent;
    return size;
}

// Destructor: frees all shapes and the name.
// @fn 0x004D0CA0 void(ecx)
extern "C" void ColArchetype_t_Destructor_004D0CA0(ColArchetype_t* self)
{
    if (self->box) {
        Mem_Free_00580EF0(self->box);
    }
    if (self->boundSphere) {
        Mem_Free_00580EF0(self->boundSphere);
    }
    if (self->orientedBox) {
        Mem_Free_00580EF0(self->orientedBox);
    }
    if (self->spheres) {
        DeleteSpheres(self->spheres);
    }
    if (self->mesh) {
        DeleteMesh(self->mesh);
    }
    if (self->lines) {
        DeleteLines(self->lines);
    }
    if (self->cylinders) {
        DeleteCylinders(self->cylinders);
    }
    String_t_Dtor_005FDB40((String_t*)&self->name);
}

// ---- CColData ----

// Classes this object's collision leaves out.
static inline uint32_t SkippedClasses(const CColData* self)
{
    return self->ignoreEntities ? ~(uint32_t)PED_CLASSES : (uint32_t)DEFAULT_SKIPPED_CLASSES;
}

// Collides the mesh with the entities. The contact normals are turned around, so that they point
// away from the entities instead of the mesh (?). A single contact that is to be ignored is left alone.
static inline void CollideMesh(CColData* self, uint32_t skipClasses)
{
    ColMesh_t_CollideEntities_004DD690(self->archetype->mesh, skipClasses, self->instance->boundSphere, self->matrix);
    bool hasContacts;
    if (g_MeshContactCount_00705260 == 1) {
        hasContacts = g_MeshContacts_0070525C[0]->hitShapeType != SHAPE_IGNORED;
    } else {
        hasContacts = g_MeshContactCount_00705260 != 0;
    }
    if (!hasContacts) {
        return;
    }
    SortMeshContacts_004DCC40();
    for (uint32_t i = 0; i < g_MeshContactCount_00705260; i++) {
        ColResult_t* contact = g_MeshContacts_0070525C[i];
        Vec4 reversed = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&reversed, &contact->normal);
        Whole(contact->normal) = reversed;
    }
}

// Virtual: fills the contact lists with what the lines and the spheres (or, without spheres, the
// mesh) touch. `ignored` is not collided with. Returns whether a line or sphere hit something;
// mesh contacts do not count.
// @fn 0x004D2060 eax(ecx,s0,s1)
extern "C" int32_t CColData_Collide_004D2060(CColData* self, CEntity* ignored, word_t unused)
{
    (void)unused;
    if (self->disabled) {
        return 0;
    }
    g_SkippedClasses_00704F5C = SkippedClasses(self);
    int32_t linesHit = 0;
    int32_t spheresHit = 0;
    ClearContacts_004D0E60();

    if (self->instance->lines) {
        MarkIgnoreEntity_004D1040(ignored);
        linesHit = ColLineList_t_Collide_004DB1F0(self->instance->lines, g_SkippedClasses_00704F5C);
        PopIgnoreEntity_004D1030();
    }

    if (self->instance->spheres) {
        MarkIgnoreEntity_004D1040(ignored);
        ColArchetype_t* instance = self->instance;
        if (AT(uint8_t, self, 0x34)) {  // only peds, and not the world
            spheresHit = ColSphereList_t_CollideEntities_004DCA50(instance->spheres, ~(uint32_t)PED_CLASSES, 0, 1, instance->boundSphere);
        } else {
            spheresHit = ColSphereList_t_Collide_004DCB40(instance->spheres, g_SkippedClasses_00704F5C, instance->boundSphere);
        }
        PopIgnoreEntity_004D1030();
    } else if (self->archetype->mesh) {
        MarkIgnoreEntity_004D1040(ignored);
        CollideMesh(self, g_SkippedClasses_00704F5C);
        PopIgnoreEntity_004D1030();
    }

    SortContacts_004D0E50();
    return linesHit || spheresHit;
}

// As Collide, with the classes to leave out given by the caller; the lines are only tested if
// asked for. The spheres are collided without marking `ignored`, so they can hit it.
// @fn 0x004D2210 eax(ecx,s0,s1,s2:b)
extern "C" int32_t CColData_CollideWithMask_004D2210(CColData* self, CEntity* ignored, uint32_t mask, bool testLines)
{
    int32_t linesHit = 0;
    int32_t spheresHit = 0;
    uint32_t skipClasses = self->ignoreEntities ? ~(uint32_t)PED_CLASSES : mask;
    ClearContacts_004D0E60();

    if (self->instance->lines && testLines) {
        MarkIgnoreEntity_004D1040(ignored);
        linesHit = ColLineList_t_Collide_004DB1F0(self->instance->lines, skipClasses);
        PopIgnoreEntity_004D1030();
    }

    if (self->instance->spheres) {
        ColArchetype_t* instance = self->instance;
        spheresHit = ColSphereList_t_Collide_004DCB40(instance->spheres, skipClasses, instance->boundSphere);
    } else if (self->archetype->mesh) {
        MarkIgnoreEntity_004D1040(ignored);
        CollideMesh(self, skipClasses);
        PopIgnoreEntity_004D1030();
    }

    SortContacts_004D0E50();
    return linesHit || spheresHit;
}

// ---- CCharColData ----

static inline CPedSpace* OwnerSpace(CCharColData* self)
{
    return ((CAutoPed*)self->owner)->pedSpace;
}

// Element of one of the space's entity vectors, with the library's range check.
static inline CEntity* CheckedElement(void* const& begin, void* const& end, uint32_t index)
{
    if (!begin || index >= (uint32_t)((CEntity**)end - (CEntity**)begin)) {
        _invalid_parameter_noinfo_00618954();
    }
    return ((CEntity**)begin)[index];
}

static inline uint32_t CollisionMask(const CEntity* entity)
{
    return ((CTypeData*)entity->typeData)->collisionMask;
}

static inline bool IsLeftOutClass(const CEntity* entity)
{
    return !g_IncludeClass100001_00704F64 && entity->classFlags == CLASS_100001;
}

static inline void SetEntityHit(ColResult_t* contact, CEntity* entity, float distance)
{
    contact->noResponse = (entity->flags & ENTITY_MESH_COLLISION) != 0;
    contact->distance = distance;
    contact->entity = entity;
    contact->hitKind = HIT_KIND_ENTITY;
}

// Collides the lines with the world, and the first of them with the entities near the owner.
// Returns whether there are line contacts.
// @fn 0x004D24B0 eax(ecx)
extern "C" int32_t CCharColData_CollideLines_004D24B0(CCharColData* self)
{
    ColLineList_t_CollideWorld_004DB050(self->instance->lines);
    ColLine_t* line = ColLineList_t_GetLine_004DB020(self->instance->lines, 0);
    CPedSpace* space = OwnerSpace(self);
    g_SkippedClasses_00704F5C = SkippedClasses(self);

    for (uint32_t i = 0; i < CPedSpace_GetNearbyEntityCount_004D2430(space); i++) {
        CEntity* entity = CheckedElement(space->entitiesBegin, space->entitiesEnd, i);
        if (!entity || (CollisionMask(entity) & g_SkippedClasses_00704F5C) || IsLeftOutClass(entity)) {
            continue;
        }
        float distance = NO_HIT_DISTANCE;
        if (ColLine_t_HitEntityClosest_004D4E80(line, entity, g_LineContacts_00705138[g_LineContactCount_0070513C], &distance)) {
            SetEntityHit(g_LineContacts_00705138[g_LineContactCount_0070513C], entity, distance);
            IncLineContactCount_004DB040();
        }
    }
    return HasLineContacts_004DB030();
}

// Collides the cylinders with the world and the entities near the owner. Returns whether they
// hit something.
// @fn 0x004D2610 eax(ecx)
extern "C" int32_t CCharColData_CollideCylinders_004D2610(CCharColData* self)
{
    ColCylinderList_t_HitWorld_004DF370(self->instance->cylinders);
    CPedSpace* space = OwnerSpace(self);
    ColResult_t result;  // never used
    ColResult_t_Constructor_004DEB10(&result);
    g_SkippedClasses_00704F5C = SkippedClasses(self);

    for (uint32_t i = 0; i < CPedSpace_GetNearbyEntityCount_004D2430(space); i++) {
        CEntity* entity = CheckedElement(space->entitiesBegin, space->entitiesEnd, i);
        if (!entity || IsLeftOutClass(entity) || (CollisionMask(entity) & g_SkippedClasses_00704F5C)) {
            continue;
        }
        ColCylinderList_t_HitEntity_004DF3A0(self->instance->cylinders, entity);
    }
    return g_ScratchResultA_00706420.hitShape != nullptr;
}

// Collides the spheres with the world (unless only peds count) and the entities near the owner,
// peds left out. Returns whether there are sphere contacts.
// @fn 0x004D2790 eax(ecx)
extern "C" int32_t CCharColData_CollideSpheres_004D2790(CCharColData* self)
{
    if (AiGoal_t_GetType_0046BAC0(self) == 0) {  // ignoreEntities
        ColSphereList_t_CollideWorld_004DB650(self->instance->spheres);
    }
    CPedSpace* space = OwnerSpace(self);
    g_SkippedClasses_00704F5C = SkippedClasses(self);

    for (uint32_t i = 0; i < CPedSpace_GetNearbyEntityCount_004D2430(space); i++) {
        CEntity* entity = CheckedElement(space->entitiesBegin, space->entitiesEnd, i);
        if (!entity || IsLeftOutClass(entity) || (CollisionMask(entity) & (g_SkippedClasses_00704F5C | PED_CLASSES))) {
            continue;
        }
        ColSphereList_t_CollideEntity_0042C173(self->instance->spheres, entity);
    }
    return HasSphereContacts_004DB590();
}

// Collides the spheres with those of the peds near the owner; the player also with the cylinders
// of hunters. Returns whether there are sphere contacts.
// @fn 0x004D2860 eax(ecx)
extern "C" int32_t CCharColData_CollideNearPeds_004D2860(CCharColData* self)
{
    CPedSpace* space = OwnerSpace(self);
    for (uint32_t i = 0; i < CPedSpace_GetNearbyPedCount_004D2450(space); i++) {
        CEntity* ped = CheckedElement(space->pedsBegin, space->pedsEnd, i);
        if (!ped || ((CColData*)ped->collisionObject)->disabled) {
            continue;
        }
        float distance = NO_HIT_DISTANCE;
        if (ColSphereList_t_CollideSphereList_004DB800(self->instance->spheres, ((CColData*)ped->collisionObject)->instance->spheres,
                                                       g_SphereContacts_00705140[g_SphereContactCount_00705144], &distance)) {
            SetEntityHit(g_SphereContacts_00705140[g_SphereContactCount_00705144], ped, distance);
            g_SphereContactCount_00705144 += 1;
        }
        // Looks for a cylinder nearer than the sphere hit; the entity is not filled in here.
        if (((CEntity*)self->owner)->classFlags == CLASS_PLAYER && ped->classFlags == CLASS_HUNTER &&
            ColSphereList_t_CollideCylinderList_004DB940(self->instance->spheres, ((CColData*)ped->collisionObject)->instance->cylinders,
                                                         g_SphereContacts_00705140[g_SphereContactCount_00705144], &distance)) {
            g_SphereContactCount_00705144 += 1;
        }
    }
    return HasSphereContacts_004DB590();
}

// Is there something where the character would stand? Collides a sphere of radius 0.3, a little
// above the position in the matrix, with the spheres of the entities near the owner.
// Returns whether there are sphere contacts, earlier ones included.
// @fn 0x004D29C0 eax(ecx)
extern "C" int32_t CCharColData_CheckStandingRoom_004D29C0(CCharColData* self)
{
    SearchSphere_t& sphere = g_StandingRoomSphere_00704F68;
    if (!(g_StandingRoomInit_00704FA0 & 1)) {
        g_StandingRoomInit_00704FA0 |= 1;
        g_StandingRoomOrigin_00704F90 = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
        atexit(Sub_00635B90);
    }
    if (!(g_StandingRoomInit_00704FA0 & 2)) {
        g_StandingRoomInit_00704FA0 |= 2;
        SearchSphere_t_Constructor_0043EA00(&sphere, &g_StandingRoomOrigin_00704F90, 0.3f);
        atexit(Sub_00635B80);
    }

    Whole(sphere.centre) = *(const Vec4*)self->matrix->m[3];
    sphere.centre.y = (float)((double)sphere.centre.y + 0.35f);
    Whole(sphere.centreCopy) = Whole(sphere.centre);

    CPedSpace* space = OwnerSpace(self);
    if (!space) {
        return 0;
    }
    g_SkippedClasses_00704F5C = SkippedClasses(self);

    for (uint32_t i = 0; i < CPedSpace_GetNearbyEntityCount_004D2430(space); i++) {
        CEntity* entity = CheckedElement(space->entitiesBegin, space->entitiesEnd, i);
        if (!entity || (CollisionMask(entity) & (g_SkippedClasses_00704F5C | NO_STANDING_ROOM_CLASSES))) {
            continue;
        }
        ColSphereList_t* spheres = ((CColData*)entity->collisionObject)->instance->spheres;
        if (!spheres || (entity->flags & ENTITY_MESH_COLLISION)) {
            continue;
        }
        float distance = NO_HIT_DISTANCE;
        if (ColSphere_t_HitSphereList_004DD940((ColSphere_t*)&sphere, spheres, g_SphereContacts_00705140[g_SphereContactCount_00705144], &distance)) {
            SetEntityHit(g_SphereContacts_00705140[g_SphereContactCount_00705144], entity, distance);
            g_SphereContactCount_00705144 += 1;
        }
    }
    return HasSphereContacts_004DB590();
}

// ---- Placing and freeing the instance ----

// Moves the bounding sphere, spheres and cylinders to the matrix and makes that the previous
// position too.
static inline void PlaceAndSavePrevious(CColData* self)
{
    ColSphere_t* local = self->archetype->boundSphere;
    ColSphere_t* world = self->instance->boundSphere;
    Vec3_TransformBy_00580410(&Whole(world->centre), &Whole(local->centre), self->matrix);
    world->radius = local->radius;
    if (self->instance->spheres) {
        ColSphereList_t_Transform_004DBE70(self->instance->spheres, self->archetype->spheres, self->matrix);
    }
    CColData_TransformCylinders_004D0EC0(self);
    CColData_SavePreviousPosition_004D2FB0(self);
}

// Puts the object at a new place without any movement in between: previous and current position
// are both the new one. Used when an entity is teleported or placed.
// @fn 0x004D30A0 void(ecx,s0)
extern "C" void CColData_ResetToMatrix_004D30A0(CColData* self, Matrix* matrix)
{
    self->matrix = matrix;
    PlaceAndSavePrevious(self);
    CColData_InvalidateTransforms_004D0FF0(self);
    PlaceAndSavePrevious(self);

    if (self->instance->lines) {
        ColLineList_t_Transform_004DB170(self->instance->lines, self->archetype->lines, self->matrix);
    }
    if (self->archetype->mesh && self->useBoxTest) {
        if (!self->instance->mesh) {
            self->instance->mesh = ColMesh_t_Clone_004DD520(self->archetype->mesh);
        }
        if (self->instance->mesh) {
            ColMesh_t_Transform_004DCF30(self->instance->mesh, self->archetype->mesh, self->matrix);
        }
        ColMesh_t_RebuildTriangles_004DCEA0(self->instance->mesh);
    }
    CColData_ComputeLocalBox_004D1700(self);
    CColData_InvalidateTransforms_004D0FF0(self);
}

// Frees the instance's spheres, mesh, lines and cylinders; the bounding shapes stay.
// @fn 0x004D31D0 void(ecx)
extern "C" void CColData_FreeInstanceShapes_004D31D0(CColData* self)
{
    if (self->instance->spheres) {
        DeleteSpheres(self->instance->spheres);
        self->instance->spheres = nullptr;
    }
    if (self->instance->mesh) {
        DeleteMesh(self->instance->mesh);
        self->instance->mesh = nullptr;
    }
    if (self->instance->lines) {
        DeleteLines(self->instance->lines);
        ColArchetype_t_SetLines_004D0990(self->instance, nullptr);
    }
    if (self->instance->cylinders) {
        DeleteCylinders(self->instance->cylinders);
        self->instance->cylinders = nullptr;
    }
}

// ---- Lines against meshes and entities ----

// `line` in the local space of `matrix`.
static inline void MakeLocalLine(ColLine_t* local, const ColLine_t* line, const Matrix* matrix)
{
    Matrix inverse = {};
    inverse.m[3][3] = 1.0f;
    Matrix_Invert_0057F450(&inverse, matrix, false);
    ColLine_t_ColLine_t_00414A60(local);
    Vec3_Sub_0060D830(&local->Start, &line->Start, matrix->m[3]);
    Vec3_Sub_0060D830(&local->End, &line->End, matrix->m[3]);
    Vec3_RotateBy_00580390(&Whole(local->Start), &Whole(local->Start), &inverse);
    Vec3_RotateBy_00580390(&Whole(local->End), &Whole(local->End), &inverse);
    ColLine_t_UpdateDirection_00414CD0(local);
}

// Does the line hit any triangle? `matrix` places the mesh in the world; null if its vertices
// are world positions already.
// @fn 0x004D4B30 eax(ecx,s0,s1)
extern "C" int32_t ColLine_t_TestMesh_004D4B30(ColLine_t* self, ColMesh_t* mesh, const Matrix* matrix)
{
    if (!matrix) {
        for (uint32_t i = 0; i < mesh->triangleCount; i++) {
            if (Line_TestTriangle_004D89C0(self, &mesh->triangles[i])) {
                return 1;
            }
        }
        return 0;
    }

    ColLine_t local;
    MakeLocalLine(&local, self, matrix);
    for (uint32_t i = 0; i < mesh->triangleCount; i++) {
        if (Line_TestTriangle_004D89C0(&local, &mesh->triangles[i])) {
            return 1;
        }
    }
    return 0;
}

// Tests the line against each triangle; `result` and `distance` keep the nearest hit, in world
// space. `matrix` as in TestMesh. Returns whether there was one.
// @fn 0x004D4C90 eax(ecx,s0,s1,s2,s3)
extern "C" int32_t ColLine_t_HitMeshClosest_004D4C90(ColLine_t* self, ColMesh_t* mesh, ColResult_t* result, float* distance, const Matrix* matrix)
{
    int32_t hit = 0;
    if (!matrix) {
        for (uint32_t i = 0; i < mesh->triangleCount; i++) {
            if (Line_HitTriangle_004D8D40(self, &mesh->triangles[i], result, distance)) {
                result->hitShape = &mesh->triangles[i];
                result->hitShapeType = SHAPE_TRIANGLE;
                result->distance = *distance;
                hit = 1;
            }
        }
        return hit;
    }

    ColLine_t local;
    MakeLocalLine(&local, self, matrix);
    for (uint32_t i = 0; i < mesh->triangleCount; i++) {
        if (Line_HitTriangle_004D8D40(&local, &mesh->triangles[i], result, distance)) {
            hit = 1;
            result->hitShape = &mesh->triangles[i];
            result->hitShapeType = SHAPE_TRIANGLE;
            Vec3_TransformBy_00580410(&Whole(result->point), &Whole(result->point), matrix);
            Vec3_RotateBy_00580390(&Whole(result->normal), &Whole(result->normal), matrix);
            result->distance = *distance;
        }
    }
    return hit;
}

// Does the line hit the entity? The bounding sphere is tried first, then the mesh or the spheres;
// without either the bounding sphere decides.
// @fn 0x004D5040 eax(ecx,s0)
extern "C" int32_t ColLine_t_TestEntity_004D5040(ColLine_t* self, CEntity* entity)
{
    CColData* colData = (CColData*)entity->collisionObject;
    ColSphereList_t* spheres = colData->instance->spheres;
    bool isMesh = colData->archetype->mesh != nullptr;
    if (!Line_TestSphere_004D7D00(self, colData->instance->boundSphere)) {
        return 0;
    }
    if (!isMesh) {
        return !spheres || ColLine_t_TestSphereList_004D4890(self, spheres);
    }

    colData = (CColData*)entity->collisionObject;
    if ((entity->flags & ENTITY_MESH_COLLISION) && colData->instance->mesh) {
        return ColLine_t_TestMesh_004D4B30(self, colData->instance->mesh, nullptr) != 0;
    }
    // the first word of the clump is its frame, which has the matrix at +0x40
    const Matrix* matrix = &AT(Matrix, AT(void*, entity->clump, 0), 0x40);
    return ColLine_t_TestMesh_004D4B30(self, colData->archetype->mesh, matrix) != 0;
}

// ---- Lines against the world ----

// World callback: adds a hit for each triangle, except for materials that lines go through or
// that the material filter drops. `userData` is the line. Returns false when the list is full.
// @fn 0x004D51C0 al(s0,s1,s2)
extern "C" bool LineWorldCb_AddResult_004D51C0(ColLine_t* line, ColTriHit_t* hit, void* userData)
{
    (void)line;
    if (g_QueryResultCount_0070526C == MAX_QUERY_RESULTS) {
        return false;
    }
    const int16_t* material = (const int16_t*)hit->material;
    if (material && *material == MATERIAL_IGNORED) {
        return true;
    }
    if (!Sub_005BC590((MaterialType_t*)material)) {  // reads through a null material, as the original does
        return true;
    }
    if (g_FilterByMaterial_00704FF0 && material && !g_MaterialStopsFilteredLine_0066A7F8[*material]) {
        return true;
    }

    ColResult_t* result = g_QueryResults_00705268[g_QueryResultCount_0070526C];
    g_QueryResultCount_0070526C += 1;
    ColLine_t* queryLine = (ColLine_t*)userData;
    // For world hits the entity field points to the triangle.
    result->entity = (CEntity*)hit->point;
    result->worldSector = hit->sector;
    result->worldAtomic = hit->world;
    result->triangleIndex = ((const WorldTriangle*)hit->point)->index;
    result->queryShapeType = SHAPE_LINE;
    result->hitShapeType = SHAPE_TRIANGLE;
    result->queryShape = queryLine;
    result->hitShape = hit->point;
    Whole(result->normal) = ((const WorldTriangle*)hit->point)->plane;

    // hit->distance is the fraction of the line up to the hit
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &queryLine->Delta, hit->distance);
    Vec3_Add_0060D800(&result->point, &offset, &queryLine->Start);
    result->noResponse = 1;
    result->distance = Vec3DistanceSquared_00415C60(&result->point, &queryLine->Start);
    result->hitKind = HIT_KIND_WORLD;
    return true;
}

// Fills the list of touched sectors with the loaded ones whose box the line crosses or starts in.
// Without streaming that is the level's only sector.
// @fn 0x004D52E0 void(ecx)
extern "C" void ColLine_t_CollectWorldSectors_004D52E0(ColLine_t* self)
{
    memset(g_CollectedSectors_00705270, 0, CLEARED_SECTORS * sizeof(g_CollectedSectors_00705270[0]));
    g_CollectedSectorCount_00706370 = 0;
    if (!g_IsLevelStreamed_00789461) {
        g_CollectedSectors_00705270[0] = g_LevelSector_00789468;
        g_CollectedSectorCount_00706370 = 1;
        return;
    }

    StreamedLevelSectorManager* manager = g_SectorManager_00789464;
    for (int32_t i = 0; i < manager->numSlots; i++) {
        StreamedLevelSector* sector = &manager->slots[i];
        if (sector->state != SECTOR_READY) {
            continue;
        }
        const World_t* world = (const World_t*)sector->firstWorld;
        ColBox_t box;
        Whole(box.min) = *(const Vec4*)world->boxMin;
        Whole(box.max) = *(const Vec4*)world->boxMax;
        if (!(g_SectorBoxResultInit_00705094 & 1)) {
            g_SectorBoxResultInit_00705094 |= 1;
            ColResult_t_Constructor_004DEB10(&g_SectorBoxResult_00705040);
            atexit(Sub_00635BF0);
        }
        float distance = NO_HIT_DISTANCE;
        if (Line_HitBox_004D7E60(self, &box, &g_SectorBoxResult_00705040, &distance) ||
            Box_ContainsPoint_004D6920(&self->Start, &box, &g_SectorBoxResult_00705040, &distance)) {
            g_CollectedSectors_00705270[g_CollectedSectorCount_00706370] = sector;
            g_CollectedSectorCount_00706370 += 1;
        }
    }
}

// How much of a sound at `point` reaches the listener: 1 if nothing is in between, else the
// lowest pass factor of the world materials in the way. The last 0.75 units before the point do
// not count. Halved if the point is in a part of the world that is not loaded.
// @fn 0x004D5470 st0(s0)
extern "C" float GetListenerOcclusion_004D5470(const Vec3* point)
{
    const Vec4* listener = (const Vec4*)&g_AudioManager_006EE908.listenerMatrix[12];
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&end, point, listener);
    float length = Vec3_Length_0060DA40(&end);
    if (length <= 0.75f) {
        return 1.0f;
    }

    Vec4 shortened = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&shortened, &end, (float)((length - 0.75) / length));
    Vec4 target = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&target, &shortened, listener);
    end = target;

    ClearQueryResults_004DD7B0();
    ColLine_t line;
    ColLine_t_ColLine_t_00415CF0(&line, listener, &end);
    if (line.LengthSquared == 0.0f) {
        return 1.0f;
    }
    g_PassFactorProduct_00704FEC = 1.0f;
    g_LowestPassFactor_00704FE4 = 1.0f;
    ColLine_t_CollectWorldSectors_004D52E0(&line);
    if (g_CollectedSectorCount_00706370 == 0) {
        return 1.0f;
    }
    for (int32_t i = 0; i < g_CollectedSectorCount_00706370; i++) {
        StreamedLevelSector* sector = g_CollectedSectors_00705270[i];
        Line_ForAllWorldTriangles_0060ED90((World_t*)sector->firstWorld, sector, &line, (void*)&LineWorldCb_All_004D4A60, &line);
    }

    float occlusion = g_LowestPassFactor_00704FE4;
    if (g_IsLevelStreamed_00789461 && !StreamedLevelSectorManager_GetSectorAtPoint_00585B90(g_SectorManager_00789464, point)) {
        occlusion = (float)(occlusion * 0.5);
    }
    if (occlusion < 0.0f) {
        occlusion = 0.0f;
    }
    return occlusion;
}
