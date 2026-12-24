// Loading of the collision archetypes and of the material table (MAT.BIN), the obstacle probe
// that a ped uses to find things to climb, and the triangle loops of the world queries.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/classes/BufferedStream.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CObstacleProbe_t.h"
#include "mh2/classes/CPed.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColPointList_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriHit_t.h"
#include "mh2/classes/ColTriQuery_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/Heap_t.h"
#include "mh2/classes/MaterialManager_t.h"
#include "mh2/classes/MaterialTextures_t.h"
#include "mh2/classes/StreamedLevelSector.h"
#include "mh2/classes/String_t.h"
#include "mh2/classes/WorldSector_t.h"

static const int32_t COLLISION_READ_SIZE = 0x4B000;
static const int32_t NUM_MATERIALS = 69;
static const int32_t TEXTURE_NAME_SIZE = 200;  // bytes per name in MAT.BIN
static const int32_t NUM_DEBUG_POINTS = 100;
static const uint32_t PROBE_COLLISION_MASK = 0x8007210;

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

// A triangle of a world sector.
struct WorldTriangle {
    uint16_t vertices[3];
    uint16_t material;
};
MH2_SIZE(WorldTriangle, 8);

extern "C" {
extern String_t g_PathBuffer_00758638;
extern String_t g_CollisionFileName_00759724;
extern String_t g_MaterialFileName_007597F4;
extern ColResult_t** g_QueryResults_00705268;
extern uint32_t g_QueryResultCount_0070526C;
extern float g_ProbeSphereScale_0069C3BC;
extern float g_ProbeSphereRadius_0069C3C0;  // also the height of the sphere above the probe's matrix
extern float g_ProbeMinDistance_00758814;
extern MaterialManager_t g_MaterialTypes_0077E918;

// Memory
// @abi 0x00580ED0 eax(s0)
void* Mem_Alloc_00580ED0(uint32_t size);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00580E30 eax()
Heap_t* GetHeap_00580E30();
// @abi 0x00580C30 eax(ecx,s0)
void* Heap_t_Alloc_00580C30(Heap_t* self, uint32_t size);

// Files and text
// @abi 0x0053CF10 eax()
String_t* Paths_GetLevelFolder_0053CF10();
// @abi 0x0053BCC0 eax(s0,s1)
BufferedStream* RawFile_Open_0053BCC0(const char* path, int32_t mode);
// @abi 0x005FDD40 eax(ecx,s0)
void* String_t_AssignString_005FDD40(String_t* self, const String_t* other);
// @abi 0x005FE050 eax(ecx,s0)
void* String_t_AppendString_005FE050(String_t* self, const String_t* other);
// @abi 0x005FDDF0 eax(ecx,s0)
void* String_t_String_t_005FDDF0(String_t* self, word_t capacity);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FE030 eax(ecx,s0:b)
String_t* String_t_AppendChar_005FE030(String_t* self, char c);
// @abi 0x005FDA80 al(ecx,s0)
bool String_t_Equals_005FDA80(String_t* self, const char* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005890A0 eax(s0)
uint32_t HashStringUpper_005890A0(const char* text);
// @abi 0x004E1150 void()
void NullStub_004E1150();

// Collision archetypes; `stream` points at the read position
// @abi 0x004E90C0 eax(s0)
word_t Stream_ReadInt_004E90C0(uint8_t** stream);
// @abi 0x004E95A0 eax(s0,s1)
StreamSphere* Stream_ReadSphere_004E95A0(StreamSphere* out, uint8_t** stream);
// @abi 0x004E95E0 eax(esi,eax)
Vec4Pair* Stream_ReadBox_004E95E0(Vec4Pair* out, uint8_t** stream);
// @abi 0x004EA670 void(s0,s1)
void LoadCollisionArchetype_004EA670(String_t* name, uint8_t** stream);
// @abi 0x004A8920 void(s0)
void SetPlayerVisionSphere_004A8920(ColSphere_t* sphere);
// @abi 0x004A8930 void(s0)
void SetPlayerVisionShape_004A8930(ColPointList_t* points);
// @abi 0x005BC7E0 void(ecx)
void MaterialManager_t_InitIds_005BC7E0(MaterialManager_t* self);
// @abi 0x005BC720 ax(s0,s1,s2)
uint16_t MaterialManager_t_GetTriangleMaterial_005BC720(StreamedLevelSector* levelSector, WorldSector_t* worldSector, WorldTriangle* triangle);

// Shapes
// @abi 0x004D1050 eax(ecx,s0)
ColSphere_t* ColSphere_t_CopyFrom_004D1050(ColSphere_t* self, const StreamSphere* other);
// @abi 0x004A1860 eax(ecx,s0)
ColSphere_t* CopyStruct28_004A1860(ColSphere_t* self, const ColSphere_t* other);
// @abi 0x004DB3B0 void(ecx,s0)
void ColPointList_t_Alloc_004DB3B0(ColPointList_t* self, uint32_t count);
// @abi 0x004DBE70 void(ecx,s0,s1)
void ColSphereList_t_Transform_004DBE70(ColSphereList_t* self, ColSphereList_t* source, Matrix* matrix);
// @abi 0x004DBE00 eax(ecx)
ColSphereList_t* ColSphereList_t_CloneEmpty_004DBE00(ColSphereList_t* self);
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, word_t index);
// @abi 0x004DB170 void(ecx,s0,s1)
void ColLineList_t_Transform_004DB170(ColLineList_t* self, ColLineList_t* source, Matrix* matrix);
// @abi 0x004DB140 eax(ecx)
ColLineList_t* ColLineList_t_CloneEmpty_004DB140(ColLineList_t* self);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x004D6410 eax(ecx,s0,s1,s2)
int32_t ColLine_t_FindClosestHit_004D6410(ColLine_t* self, uint32_t mask, ColResult_t* result, float* distance);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);

// @abi 0x00518330 void(ecx)
void CObstacleProbe_t_ClearDebugPoints_00518330(CObstacleProbe_t* self);
// @abi 0x00518610 void(ecx)
void CObstacleProbe_t_UpdateSpherePos_00518610(CObstacleProbe_t* self);
// @abi 0x004F7100 void(ecx,s0)
void CCharacter_SetGroundFromCollision_004F7100(CCharacter* self, const ColResult_t* hit);

// Vectors: these read and write three floats, all but the last, which copies whole vectors
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec4* out, const Vec4* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec4* a, const Vec4* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec4* v);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(Matrix* self);

// Shape against one triangle; they return the touched point, the normal and how deep the sphere
// is in it, or how far along the line it is (0 to 1).
// @abi 0x0060E0E0 eax(esi,ebx,edi,s0,s1,s2,s3)
int32_t Sphere_IntersectTriangle_0060E0E0(const Vec4* v0, const Vec4* v1, const Vec4* v2, void* sphere, Vec4* point, Vec4* normal, float* depth);
// @abi 0x0060DBE0 eax(esi,ebx,edi,s0,s1,s2,s3)
int32_t Line_IntersectTriangle_0060DBE0(const Vec4* v0, const Vec4* v1, const Vec4* v2, void* line, Vec4* point, Vec4* normal, float* distance);
}

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline Vec4* PositionOf(Matrix* matrix)
{
    return (Vec4*)matrix->m[3];
}

// Where the ped stands: the position of its root frame.
static inline Vec4* PedPosition(CPed* ped)
{
    return PositionOf(&((Clump_t*)ped->clump)->rootFrame->local);
}

// Reads the "visplayer" archetype: the sphere and the points used to see whether the player is
// visible. The box and the counts of the other shapes are read and thrown away.
// @fn 0x004EB220 void(s0)
extern "C" void LoadVisPlayerArchetype_004EB220(uint8_t** stream)
{
    StreamSphere buffer;
    StreamSphere bounds = *Stream_ReadSphere_004E95A0(&buffer, stream);
    ColSphere_t* sphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
    if (sphere != nullptr) {
        sphere = ColSphere_t_CopyFrom_004D1050(sphere, &bounds);
    }
    SetPlayerVisionSphere_004A8920(sphere);

    Vec4Pair box;
    Stream_ReadBox_004E95E0(&box, stream);

    int32_t count = (int32_t)Stream_ReadInt_004E90C0(stream);
    if (count > 0) {
        ColPointList_t* list = (ColPointList_t*)Mem_Alloc_00580ED0(sizeof(ColPointList_t));
        if (list != nullptr) {
            list->points = nullptr;
            list->count = 0;
            list->transformed = 0;
        }
        ColPointList_t_Alloc_004DB3B0(list, (uint32_t)count);  // no check for a failed allocation
        SetPlayerVisionShape_004A8930(list);
        for (int32_t i = 0; i < count; i++) {
            StreamSphere point = *Stream_ReadSphere_004E95A0(&buffer, stream);
            list->points[i] = Vec4{point.centre.x, point.centre.y, point.centre.z, 0.0f};
            Stream_ReadInt_004E90C0(stream);
        }
    }
    Stream_ReadInt_004E90C0(stream);
    Stream_ReadInt_004E90C0(stream);
    Stream_ReadInt_004E90C0(stream);
    Stream_ReadInt_004E90C0(stream);
}

// Loads the level's collision archetypes. Returns 0 if the file is missing or cannot be read.
// @fn 0x004EBAD0 eax()
extern "C" int32_t LoadCollisionFile_004EBAD0()
{
    String_t_AssignString_005FDD40(&g_PathBuffer_00758638, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&g_PathBuffer_00758638, &g_CollisionFileName_00759724);
    BufferedStream* file = RawFile_Open_0053BCC0(g_PathBuffer_00758638.text, 1);
    if (file == nullptr) {
        return 0;
    }

    uint32_t size = CallThis<uint32_t>(VFUNC(file, 0x8), file);
    uint8_t* data = (uint8_t*)Mem_Alloc_00580ED0(size);
    CallThis<void>(VFUNC(file, 0xC), file, data, COLLISION_READ_SIZE);  // read
    if (!CallThis<bool>(VFUNC(file, 0x4), file)) {
        return 0;  // the original leaks the file and the buffer here
    }
    CallThis<void>(VFUNC(file, 0x18), file);  // close

    int32_t count = *(int32_t*)data;
    uint8_t* cursor = data + 4;
    String_t name;
    String_t_String_t_005FDDF0(&name, 40);
    for (int32_t i = 0; i < count; i++) {
        name.length = 0;
        for (; *cursor != 0; cursor++) {
            String_t_AppendChar_005FE030(&name, (char)*cursor);
        }
        cursor++;

        // The name with its terminator is padded to a multiple of four bytes.
        int32_t remainder = (name.length + 1) % 4;
        if (remainder != 0) {
            cursor += 4 - remainder;
        }

        if (String_t_Equals_005FDA80(&name, "visplayer")) {
            LoadVisPlayerArchetype_004EB220(&cursor);
        } else {
            LoadCollisionArchetype_004EA670(&name, &cursor);
        }
    }
    Mem_Free_00580EF0(data);
    NullStub_004E1150();  // log: "loaded %d collision archetypes\n", count
    String_t_Dtor_005FDB40(&name);
    return 1;
}

// Moves the probe's copies of the ped's shapes to where the probe's matrix is. The spheres of
// both lists forget where they were before.
// @fn 0x00518100 void(ecx)
extern "C" void CObstacleProbe_t_UpdateProbeShapes_00518100(CObstacleProbe_t* self)
{
    ColSphereList_t*& pedSpheres = AT(ColSphereList_t*, self, 0x8);
    ColSphereList_t*& spheres = AT(ColSphereList_t*, self, 0xC);
    ColLineList_t*& pedLines = AT(ColLineList_t*, self, 0x10);
    ColLineList_t*& lines = AT(ColLineList_t*, self, 0x14);

    spheres->transformed = 0;
    ColSphereList_t_Transform_004DBE70(spheres, pedSpheres, self->matrix);
    for (uint32_t i = 0; i < pedSpheres->count; i++) {
        ColSphere_t* from = ColSphereList_t_GetSphere_004DB640(pedSpheres, i);
        ColSphere_t* to = ColSphereList_t_GetSphere_004DB640(pedSpheres, i);
        Whole(to->prevCentre) = Whole(from->centre);
        from = ColSphereList_t_GetSphere_004DB640(spheres, i);
        to = ColSphereList_t_GetSphere_004DB640(spheres, i);
        Whole(to->prevCentre) = Whole(from->centre);
    }

    lines->transformed = 0;
    ColLineList_t_Transform_004DB170(lines, pedLines, self->matrix);

    ColSphere_t* pedBound = AT(ColSphere_t*, self, 0x18);
    ColSphere_t* bound = AT(ColSphere_t*, self, 0x1C);
    Vec3_TransformBy_00580410(&Whole(bound->centre), &Whole(pedBound->centre), self->matrix);
    bound->radius = pedBound->radius;
}

// The words at D0, 104 and 11C stay unset.
// @fn 0x00518360 eax(ecx)
extern "C" CObstacleProbe_t* CObstacleProbe_t_Ctor_00518360(CObstacleProbe_t* self)
{
    const Vec4 zero = {0.0f, 0.0f, 0.0f, 0.0f};

    self->ped = nullptr;
    AT(ColSphereList_t*, self, 0x8) = nullptr;
    AT(ColSphereList_t*, self, 0xC) = nullptr;
    AT(ColLineList_t*, self, 0x10) = nullptr;
    AT(ColLineList_t*, self, 0x14) = nullptr;
    AT(ColSphere_t*, self, 0x18) = nullptr;
    AT(ColSphere_t*, self, 0x1C) = nullptr;
    AT(ColSphere_t*, self, 0x20) = nullptr;
    self->sphere = nullptr;
    ColResult_t_Constructor_004DEB10(&self->contact);
    ColResult_t_Constructor_004DEB10(&AT(ColResult_t, self, 0x7C));

    self->maxClimb = 0.0f;
    AT(float, self, 0xD8) = 0.0f;
    self->highestY = 0.0f;
    AT(Vec4, self, 0xE0) = zero;
    AT(bool, self, 0xF0) = false;
    AT(Vec4, self, 0xF4) = zero;
    self->startY = 0.0f;
    AT(Vec4, self, 0x10C) = zero;
    AT(float, self, 0x120) = 0.0f;
    ColResult_t_Constructor_004DEB10(&AT(ColResult_t, self, 0x124));

    AT(float, self, 0x17C) = 0.0f;
    self->hit = false;
    self->climbingOn = false;
    AT(uint8_t, self, 0x180) = 0;
    AT(uint8_t, self, 0x181) = 0;
    AT(uint8_t, self, 0x182) = 0;
    AT(uint8_t, self, 0x183) = 0;
    self->debugPointCount = 0;
    Vec4* debugPoints = (Vec4*)self->debugPoints;
    for (int32_t i = 0; i < NUM_DEBUG_POINTS; i++) {
        debugPoints[i] = zero;
    }

    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(sizeof(Matrix));
    if (matrix != nullptr) {
        memset(matrix, 0, sizeof(Matrix));
        matrix->m[3][3] = 1.0f;
    }
    Matrix_SetIdentity_0057E390(matrix);  // no check for a failed allocation
    self->matrix = matrix;
    Matrix_SetIdentity_0057E390(matrix);
    CObstacleProbe_t_ClearDebugPoints_00518330(self);
    return self;
}

// A new copy of a sphere, null if there is no memory.
static ColSphere_t* CloneSphere(const ColSphere_t* source)
{
    ColSphere_t* sphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
    if (sphere != nullptr) {
        sphere = CopyStruct28_004A1860(sphere, source);
    }
    return sphere;
}

// Takes over the ped's collision shapes and makes the copies that move with the probe.
// @fn 0x005184C0 void(ecx)
extern "C" void CObstacleProbe_t_CreateShapes_005184C0(CObstacleProbe_t* self)
{
    ColSphereList_t*& pedSpheres = AT(ColSphereList_t*, self, 0x8);
    ColLineList_t*& pedLines = AT(ColLineList_t*, self, 0x10);
    ColSphere_t*& pedBound = AT(ColSphere_t*, self, 0x18);
    ColSphere_t*& localSphere = AT(ColSphere_t*, self, 0x20);

    CColData* colData = (CColData*)self->ped->collisionObject;
    if (colData == nullptr) {
        return;
    }
    pedLines = colData->archetype->lines;
    AT(ColLineList_t*, self, 0x14) = ColLineList_t_CloneEmpty_004DB140(pedLines);
    pedSpheres = colData->archetype->spheres;
    AT(ColSphereList_t*, self, 0xC) = ColSphereList_t_CloneEmpty_004DBE00(pedSpheres);
    pedBound = colData->archetype->boundSphere;
    AT(ColSphere_t*, self, 0x1C) = CloneSphere(pedBound);

    ColSphere_t* first = ColSphereList_t_GetSphere_004DB640(pedSpheres, 0);
    g_ProbeSphereRadius_0069C3C0 = first->radius * g_ProbeSphereScale_0069C3BC;

    // The probe's own sphere, at the height of the ped's second one
    ColSphere_t* sphere = (ColSphere_t*)Mem_Alloc_00580ED0(sizeof(ColSphere_t));
    if (sphere != nullptr) {
        memset(sphere, 0, sizeof(ColSphere_t));
    }
    localSphere = sphere;
    ColSphere_t* second = ColSphereList_t_GetSphere_004DB640(pedSpheres, 1);
    const Vec4 centre = {0.0f, second->centre.y, 0.0f, 0.0f};
    Whole(localSphere->centre) = centre;  // no check for a failed allocation
    Whole(localSphere->prevCentre) = centre;
    float radius = g_ProbeSphereRadius_0069C3C0;
    localSphere->radius = radius;
    localSphere->radiusSq = radius * radius;
    self->sphere = CloneSphere(localSphere);
}

// Moves the probe's matrix along the normal of a contact. ColResult_t::distance is squared here.
static void PushAlongNormal(CObstacleProbe_t* self, ColResult_t* hit, double extra)
{
    float radius = self->sphere->radius;
    float distance = (float)sqrt(hit->distance);
    float depth = (float)((double)radius - distance + extra);
    Vec4 push = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&push, &Whole(hit->normal), depth);
    Vec4 position = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&position, PositionOf(self->matrix), &push);
    *PositionOf(self->matrix) = position;
}

// Moves the probe out of one contact, or with null out of all results of the last query.
// @fn 0x005186A0 void(ecx,s0)
extern "C" void CObstacleProbe_t_PushOutOfCollision_005186A0(CObstacleProbe_t* self, ColResult_t* hit)
{
    if (hit != nullptr) {
        PushAlongNormal(self, hit, 0.0);
    } else {
        for (uint32_t i = 0; i < g_QueryResultCount_0070526C; i++) {
            PushAlongNormal(self, g_QueryResults_00705268[i], 0.001f);
        }
    }
    CObstacleProbe_t_UpdateSpherePos_00518610(self);
}

// Notes how far the probe has come across the ground, less the width of its sphere; with
// `keepLargest` only if that is further than before. True if it is beyond the limit.
// @fn 0x00518860 al(ecx,s0:b)
extern "C" bool CObstacleProbe_t_CheckDistance_00518860(CObstacleProbe_t* self, bool keepLargest)
{
    float& furthest = AT(float, self, 0xD8);

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, PositionOf(self->matrix), &AT(Vec4, self, 0x10C));
    offset.y = 0.0f;
    float length = (float)fabs(Vec3_Length_0060DA40(&offset));
    float distance = (float)(length - ((double)g_ProbeSphereRadius_0069C3C0 + g_ProbeSphereRadius_0069C3C0));
    if (keepLargest) {
        float previous = furthest;
        furthest = previous < distance ? distance : previous;
    } else {
        furthest = distance;
    }
    return g_ProbeMinDistance_00758814 < distance;
}

// How high the ped is above the floor (0.2 too much), 20 if there is no floor within 20 below
// it. A floor that is found becomes the ped's ground.
// @fn 0x00518F20 st0(ecx)
extern "C" float CObstacleProbe_t_GetFloorHeight_00518F20(CObstacleProbe_t* self)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 400.0f;  // squared: the length of the line
    float height = 20.0f;

    Vec4 start = *PedPosition(self->ped);
    start.y = (float)((double)start.y + 0.2f);
    Whole(line.Start) = start;
    ColLine_t_UpdateDirection_00414CD0(&line);

    const Vec4 down = {0.0f, 20.0f, 0.0f, 0.0f};
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&end, &start, &down);
    Whole(line.End) = end;
    ColLine_t_UpdateDirection_00414CD0(&line);

    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0) {
        height = start.y - hit.point.y;
        CCharacter_SetGroundFromCollision_004F7100(self->ped, &hit);
    }
    return height;
}

static inline bool IsNearZero(float v)
{
    return fabs(v) <= 1e-5f;
}

// Whether the ped has passed the place it climbs over: it is on the far side, seen along the
// stored direction, and further from it than the probe went. Only in probe states 4 and 6.
// @fn 0x005190B0 al(ecx)
extern "C" bool CObstacleProbe_t_HasPassedObstacle_005190B0(CObstacleProbe_t* self)
{
    int32_t state = AT(int32_t, self, 0xD0);
    if ((state != 4 && state != 6) || !AT(bool, self, 0xF0)) {
        return false;
    }

    float limit = AT(float, self, 0xD8) + g_ProbeSphereRadius_0069C3C0;
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, PedPosition(self->ped), &AT(Vec4, self, 0xE0));

    Vec4 direction = offset;
    if (!IsNearZero(direction.x) || !IsNearZero(direction.y) || !IsNearZero(direction.z)) {
        float scale = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, scale);
    }
    if (!(Vec3_Dot_0060D8E0(&direction, &AT(Vec4, self, 0xF4)) > 0.0f)) {
        return false;
    }
    offset.y = 0.0f;
    return limit < Vec3_Length_0060DA40(&offset);
}

// Height of the floor within half a unit above or below a position. The position's own height
// if there is none or if it is too steep.
// @fn 0x00519200 st0(s0)
extern "C" float CObstacleProbe_t_RayDown_00519200(const Vec4* position)
{
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = 2.0f;  // squared: more than the length of the line
    float height = position->y;

    const Vec4 half = {0.0f, 0.5f, 0.0f, 0.0f};
    Vec4 start = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&start, position, &half);
    Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&end, position, &half);
    Whole(line.Start) = start;
    ColLine_t_UpdateDirection_00414CD0(&line);
    Whole(line.End) = end;
    ColLine_t_UpdateDirection_00414CD0(&line);

    if (ColLine_t_FindClosestHit_004D6410(&line, PROBE_COLLISION_MASK, &hit, &distance) != 0 && hit.normal.y > 0.6f) {
        height = hit.point.y;
    }
    return height;
}

// Frees an array that has its element count in the word before it.
static void FreeCountedArray(void* array)
{
    if (array != nullptr) {
        Mem_Free_00580EF0((uint8_t*)array - 4);
    }
}

// Frees what the probe owns; the shapes at 8, 10 and 18 are the ped's.
// @fn 0x0051C4D0 void(ecx)
extern "C" void CObstacleProbe_t_Destroy_0051C4D0(CObstacleProbe_t* self)
{
    if (self->matrix != nullptr) {
        Mem_Free_00580EF0(self->matrix);
    }
    self->matrix = nullptr;

    ColSphereList_t*& spheres = AT(ColSphereList_t*, self, 0xC);
    if (spheres != nullptr) {
        ColSphereList_t* list = spheres;
        if (AT(void*, list, 0x10) != nullptr) {
            Mem_Free_00580EF0(AT(void*, list, 0x10));
        }
        FreeCountedArray(list->spheres);
        Mem_Free_00580EF0(list);
    }
    spheres = nullptr;

    ColLineList_t*& lines = AT(ColLineList_t*, self, 0x14);
    if (lines != nullptr) {
        ColLineList_t* list = lines;
        FreeCountedArray(list->lines);
        Mem_Free_00580EF0(list);
    }
    lines = nullptr;

    ColSphere_t*& bound = AT(ColSphere_t*, self, 0x1C);
    if (bound != nullptr) {
        Mem_Free_00580EF0(bound);
    }
    bound = nullptr;

    ColSphere_t*& localSphere = AT(ColSphere_t*, self, 0x20);
    if (localSphere != nullptr) {
        Mem_Free_00580EF0(localSphere);
    }
    localSphere = nullptr;

    if (self->sphere != nullptr) {
        Mem_Free_00580EF0(self->sphere);
    }
    self->sphere = nullptr;
}

// Loads which textures belong to which material, from the level's file or else the global one:
// the number of materials, the number of textures of each, then all texture names.
// @fn 0x005BC820 void(ecx)
extern "C" void MaterialManager_t_LoadMatBin_005BC820(MaterialManager_t* self)
{
    AT(uint8_t, self, 0x2B4) = 0;
    String_t path;
    String_t_String_t_005FDE20(&path, Paths_GetLevelFolder_0053CF10());
    String_t_AppendString_005FE050(&path, &g_MaterialFileName_007597F4);
    BufferedStream* file = RawFile_Open_0053BCC0(path.text, 1);
    if (file == nullptr) {
        file = RawFile_Open_0053BCC0("\\levels\\global\\data\\MAT.BIN", 1);  // must exist
    }
    uint32_t size = CallThis<uint32_t>(VFUNC(file, 0x8), file);
    uint8_t* data = (uint8_t*)Mem_Alloc_00580ED0(size);
    CallThis<void>(VFUNC(file, 0xC), file, data, size);  // read
    CallThis<void>(VFUNC(file, 0x18), file);             // close

    int32_t numMaterials = *(int32_t*)data;
    uint8_t* cursor = data + 4;
    for (int32_t id = 0; id < NUM_MATERIALS; id++) {
        MaterialTextures_t* textures = &self->textures[id];
        if (id < numMaterials) {
            int32_t count = *(int32_t*)cursor;
            textures->count = count;
            if (count != 0) {
                textures->hashes = (int32_t*)Heap_t_Alloc_00580C30(GetHeap_00580E30(), (uint32_t)count * 4);
            } else {
                textures->hashes = nullptr;
            }
            cursor += 4;
        } else {
            textures->count = 0;
            textures->hashes = nullptr;
        }
    }
    for (int32_t id = 0; id < numMaterials; id++) {
        MaterialTextures_t* textures = &self->textures[id];
        for (int32_t i = 0; i < textures->count; i++) {
            uint32_t hash = HashStringUpper_005890A0((const char*)cursor);
            textures->hashes[i] = (int32_t)hash;
            cursor += TEXTURE_NAME_SIZE;
        }
    }
    MaterialManager_t_InitIds_005BC7E0(self);
    Mem_Free_00580EF0(data);
    String_t_Dtor_005FDB40(&path);
}

// Whether the sphere's centre lies in the box made larger by the radius on every side.
// `bounds` holds the lowest corner, then the highest.
// @fn 0x005CCDF0 al(s0,s1)
extern "C" bool SphereIntersectsBox_005CCDF0(const ColSphere_t* sphere, const Vec4* bounds)
{
    float radius = sphere->radius;
    float minX = bounds[0].x - radius;
    float minY = bounds[0].y - radius;
    float minZ = bounds[0].z - radius;
    float maxX = bounds[1].x + radius;
    float maxY = bounds[1].y + radius;
    float maxZ = bounds[1].z + radius;
    const Vec3& centre = sphere->centre;
    return minX <= centre.x && maxX >= centre.x
        && minY <= centre.y && maxY >= centre.y
        && minZ <= centre.z && maxZ >= centre.z;
}

// Tells the query's callback about a triangle that was hit. False if it wants no more.
static bool ReportTriangle(ColTriQuery_t* query, WorldSector_t* sector, WorldTriangle* triangle,
                           const Vec4* const vertices[3], const Vec4& normal, float distance)
{
    int16_t material = (int16_t)MaterialManager_t_GetTriangleMaterial_005BC720(
        (StreamedLevelSector*)query->world, (WorldSector_t*)query->sector, triangle);

    ColTriHit_t hit;
    hit.sector = sector;
    hit.world = query->world;
    hit.point = &hit.normal;  // not a point: the triangle's part of this record (normal, index, corners)
    hit.material = &g_MaterialTypes_0077E918.ids[material];
    hit.distance = distance;
    Whole(hit.normal) = normal;
    hit.triangleIndex = (int32_t)(triangle - (WorldTriangle*)sector->triangles);
    hit.vertex0 = (void*)vertices[0];
    hit.vertex1 = (void*)vertices[1];
    hit.vertex2 = (void*)vertices[2];
    return CallC<bool>(query->callback, query->shape, &hit, query->userData);
}

// Tests a sphere against the triangles from `first` up to `end`. False if the callback stopped it.
// @fn 0x0060EA70 al(s0,s1,s2)
extern "C" bool SphereTriangleRange_Callback_0060EA70(WorldTriangle* first, WorldTriangle* end, ColTriQuery_t* query)
{
    void* sphere = query->shape;
    WorldSector_t* sector = (WorldSector_t*)query->sector;
    const Vec4* positions = (const Vec4*)sector->vertices;
    for (WorldTriangle* triangle = first; triangle != end; triangle++) {
        const Vec4* vertices[3] = {
            &positions[triangle->vertices[0]],
            &positions[triangle->vertices[1]],
            &positions[triangle->vertices[2]],
        };
        Vec4 point;  // not passed on
        Vec4 normal;
        float depth;
        if (Sphere_IntersectTriangle_0060E0E0(vertices[0], vertices[1], vertices[2], sphere, &point, &normal, &depth) != 0
            && !ReportTriangle(query, sector, triangle, vertices, normal, depth)) {
            return false;
        }
    }
    return true;
}

// Tests a line against the triangles from `first` up to `end`. False if the callback stopped it.
// @fn 0x0060EC20 al(s0,s1,s2)
extern "C" bool LineTriangleRange_Callback_0060EC20(WorldTriangle* first, WorldTriangle* end, ColTriQuery_t* query)
{
    void* line = query->shape;
    WorldSector_t* sector = (WorldSector_t*)query->sector;
    const Vec4* positions = (const Vec4*)sector->vertices;
    for (WorldTriangle* triangle = first; triangle != end; triangle++) {
        const Vec4* vertices[3] = {
            &positions[triangle->vertices[0]],
            &positions[triangle->vertices[1]],
            &positions[triangle->vertices[2]],
        };
        Vec4 point;  // not passed on
        Vec4 normal;
        float distance;
        if (Line_IntersectTriangle_0060DBE0(vertices[0], vertices[1], vertices[2], line, &point, &normal, &distance) != 0
            && !ReportTriangle(query, sector, triangle, vertices, normal, distance)) {
            return false;
        }
    }
    return true;
}
