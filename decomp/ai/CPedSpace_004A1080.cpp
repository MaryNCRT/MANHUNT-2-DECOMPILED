// How an AI ped keeps clear of what is around it: CPedSpace sweeps the ped's body along its
// movement against triangles, spheres and other peds, and bends the direction around what it
// would hit. Also the sorting of squad members, the navigation nodes a ped can see, and the
// angles between a ped and its target.
#include "mh2/call.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/CAutoPed.h"
#include "mh2/classes/CNavNodeFinder_t.h"
#include "mh2/classes/CNavigation.h"
#include "mh2/classes/CPedHead.h"
#include "mh2/classes/CPedSpace.h"
#include "mh2/classes/CRelativePerception_t.h"
#include "mh2/classes/CSquad.h"
#include "mh2/classes/CSquadController.h"
#include "mh2/classes/Clump_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/Frame_t.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/PtrListNode_t.h"
#include "mh2/classes/PtrList_t.h"
#include "mh2/classes/SearchSphere_t.h"

// std::vector as MSVC 2005 lays it out.
template <class T> struct StdVector {
    void* container;  // iterator debugging word, not used here
    T* first;
    T* last;
    T* end;  // end of the storage
};

// Checked iterator of the same library.
template <class T> struct StdVectorIterator {
    void* container;
    T* position;
};

static const float NO_LIMIT = 3.4028234663852886e+38f;
static const float NEARLY_ZERO = 9.999999747378752e-06f;
static const float AVOID_DISTANCE = 0.55f;  // the radius a ped keeps free around itself
static const float LOOK_AHEAD = 10.0f;
static const float NO_ANGLE = 720.0f;       // for something that does not move
enum { MAX_CLASSIFIED_NODES = 8 };

extern "C" {
extern const Vec4 g_AxisY_006B3228;
extern float g_SquadMemberDistances_006EAFFC[8];  // squared, goes with CSquad::sortedMembers
extern uint32_t g_GameTimeMs_006ECE6C;

void _invalid_parameter_noinfo_00618954();

void Vec3_Add_0060D800(void* out, const void* a, const void* b);
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
void Vec3_Negate_0060D8C0(void* out, const void* v);
float Vec3_Dot_0060D8E0(const void* a, const void* b);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
int32_t Vec3IsZero_0041A300(const void* self);
void Vec3Normalise_0041A840(void* self);
void* Vec3ScaleAssign_00414C60(void* self, float scale);
Vec4* Vec3Negate_0043E9D0(Vec4* out, const Vec4* v);
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
float AngleBetweenVectorsDeg_00422760(const void* a, const void* b);

void PtrList_t_Clear_00605A80(PtrList_t* self);
PtrListNode_t* PtrList_t_PushFront_00556F10(PtrList_t* self, void* data);
void* VectorEraseRange_005C2470(void* self, void* result, void* firstContainer, void* first, void* lastContainer, void* last);
void VectorPushBack4_004ACA20(void* self, const void* value);

void Segment_ClosestPoint_004DA250(const void* point, const void* start, const void* end, void* closest);
float Triangle_PlaneDistance_004D6990(const void* point, const void* triangle);
int32_t Triangle_ContainsPoint_004D69C0(const void* point, const void* triangle);
void Triangle_ClosestEdgePoint_004DAB50(const void* triangle, void* point);
bool Ray_SphereFraction_004DA550(const void* start, const void* end, const void* unused, const void* centre, float radius,
                                 float* fraction);
int32_t Ray_HitPlane_004D93F0(void* point, const void* direction, const void* triangle, float* distance);

ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
int32_t ColLine_t_TestAll_004D63A0(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                   int32_t boundsOnly, uint8_t filterByMaterial);
int32_t ColLine_t_TestEntities_004D5F80(ColLine_t* self, uint32_t mask, int32_t testMeshes, int32_t testShapes,
                                        int32_t boundsOnly);
void MarkIgnoreEntity_004D1040(void* entity);
void PopIgnoreEntity_004D1030();

void* CNavigation_GetFirstPathNode_004031F6(CNavigation* self);
word_t CCombat_t_HasMeleeWeapon_00496050(void* self);
int32_t CPedSpace_SweepNearest_004A2EA0(CPedSpace* self, const Vec4* direction, float distance, int32_t* hitEdge);
}
// @abi 0x00618954 void()
// @abi 0x0060D800 void(s0,s1,s2)
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D8C0 void(s0,s1)
// @abi 0x0060D8E0 st0(s0,s1)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x0041A300 eax(ecx)
// @abi 0x0041A840 void(ecx)
// @abi 0x00414C60 eax(ecx,s0)
// @abi 0x0043E9D0 eax(s0,s1)
// @abi 0x004308D0 eax(s0,s1,s2)
// @abi 0x00422760 st0(ecx,s0)
// @abi 0x00605A80 void(ecx)
// @abi 0x00556F10 eax(ecx,s0)
// @abi 0x005C2470 eax(ecx,s0,s1,s2,s3,s4)
// @abi 0x004ACA20 void(ecx,s0)
// @abi 0x004DA250 void(s0,s1,s2,s3)
// @abi 0x004D6990 st0(s0,s1)
// @abi 0x004D69C0 eax(s0,s1)
// @abi 0x004DAB50 void(s0,s1)
// @abi 0x004DA550 al(s0,s1,s2,s3,s4,s5)
// @abi 0x004D93F0 eax(s0,s1,s2,s3)
// @abi 0x00414A60 eax(ecx)
// @abi 0x00414CD0 void(ecx)
// @abi 0x004D63A0 eax(ecx,s0,s1,s2,s3,s4:b)
// @abi 0x004D5F80 eax(ecx,s0,s1,s2,s3)
// @abi 0x004D1040 void(s0)
// @abi 0x004D1030 void()
// @abi 0x004031F6 eax(ecx)
// @abi 0x00496050 eax(ecx)
// @abi 0x004A2EA0 eax(ecx,s0,s1,s2)

static inline CNavigation* NavigationOf(const void* ped) { return (CNavigation*)((CAutoPed*)ped)->navigation; }

// Row of the entity's root frame matrix: 0 right, 2 forward, 3 position.
static inline const Vec4* FrameRow(const void* entity, int row)
{
    Clump_t* clump = (Clump_t*)((CEntity*)entity)->clump;
    return (const Vec4*)&clump->rootFrame->local.m[row];
}

// Starts a walk over the list with its own cursor; returns the first item, null for an empty list.
static inline void* FirstItem(PtrList_t* list)
{
    PtrListNode_t* node = list->head;
    list->cursor = node;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

static inline void* NextItem(PtrList_t* list)
{
    PtrListNode_t* node = list->cursor;
    if (!node) {
        return nullptr;
    }
    void* item = node->data;
    list->cursor = node->next;
    return item;
}

// Empties a vector of words, with the library's checks of end() and begin().
static inline void ClearWordVector(StdVector<int32_t>* vector)
{
    int32_t* last = vector->last;
    if (vector->first > last) {
        _invalid_parameter_noinfo_00618954();
    }
    int32_t* first = vector->first;
    if (first > vector->last) {
        _invalid_parameter_noinfo_00618954();
    }
    StdVectorIterator<int32_t> result;
    VectorEraseRange_005C2470(vector, &result, vector, first, vector, last);
}

static inline void ScaleToUnitLength(Vec4* v)
{
    Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
}

static inline void NormaliseUnlessNearlyZero(Vec4* v)
{
    bool nearlyZero = __builtin_fabsf(v->x) <= NEARLY_ZERO && __builtin_fabsf(v->y) <= NEARLY_ZERO &&
                      __builtin_fabsf(v->z) <= NEARLY_ZERO;
    if (!nearlyZero) {
        ScaleToUnitLength(v);
    }
}

// ---- Squads ----

static inline int32_t& InFormation(void* ped)
{
    return ((CSquadController*)((CAutoPed*)ped)->squadController)->inFormation;
}

// Takes the first maxMembers of the member list, sorts them by how near they are to where the first
// sorted member is heading (the first node of its path, else its target point), nearest first, and
// marks them as being in the formation. The other members go to sortedList, however near they are.
// @fn 0x004A1080 void(ecx)
extern "C" void CSquad_SortMembers_004A1080(CSquad* self)
{
    float* distances = g_SquadMemberDistances_006EAFFC;

    PtrList_t_Clear_00605A80(&self->sortedList);
    for (void* member = FirstItem(&self->members); member; member = NextItem(&self->members)) {
        InFormation(member) = 0;
    }
    distances[0] = 0.0f;
    for (uint32_t i = 1; i < self->maxMembers; i++) {
        distances[i] = NO_LIMIT;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    const Vec4* goal;
    if (CNavigation_GetFirstPathNode_004031F6(NavigationOf(self->sortedMembers[0]))) {
        goal = (const Vec4*)CNavigation_GetFirstPathNode_004031F6(NavigationOf(self->sortedMembers[0]));
    } else {
        goal = (const Vec4*)&NavigationOf(self->sortedMembers[0])->targetPoint.m_pos;
    }
    Vec4 destination = *goal;

    int32_t count = 0;
    for (void* member = FirstItem(&self->members); member; member = NextItem(&self->members)) {
        if ((uint32_t)count == self->maxMembers) {
            break;
        }
        Vec3_Sub_0060D830(&offset, &destination, &NavigationOf(member)->m_posPos);
        float distanceSq = Vec3_LengthSquared_0060DA30(&offset);

        // Farther members move up one place to make room.
        int32_t place = count;
        while (place != 0 && !(distances[place - 1] < distanceSq)) {
            distances[place] = distances[place - 1];
            self->sortedMembers[place] = self->sortedMembers[place - 1];
            place--;
        }
        distances[place] = distanceSq;
        self->sortedMembers[place] = (CPed*)member;
        count++;
    }

    self->dirty = count;  // the number of sorted members, despite the name
    for (uint32_t i = 0; i < (uint32_t)self->dirty; i++) {
        InFormation(self->sortedMembers[i]) = 1;
    }

    self->members.cursor = self->members.head;
    self->sortedList.cursor = self->sortedList.head;
    for (void* member = NextItem(&self->members); member; member = NextItem(&self->members)) {
        if (InFormation(member) == 0) {
            PtrList_t_PushFront_00556F10(&self->sortedList, member);
        }
    }
}

// ---- CPedSpace: sweeps and avoidance ----

// What the last sweep hit, one result for each kind of obstacle.
static inline ColResult_t* TriangleHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x88); }
static inline ColResult_t* SphereHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x130); }
static inline ColResult_t* PedHit(CPedSpace* self) { return &AT(ColResult_t, self, 0x1D8); }

// Point and normal of the obstacle ahead, the average of the nearest hits on either side.
static inline Vec4* ObstaclePoint(CPedSpace* self) { return &AT(Vec4, self, 0x280); }
static inline Vec4* ObstacleNormal(CPedSpace* self) { return &AT(Vec4, self, 0x290); }
// The sweep's nearest triangle was touched at an edge.
static inline int32_t* HitTriangleEdge(CPedSpace* self) { return &AT(int32_t, self, 0x2A0); }
// Only a wall is in the way, and it is not met head-on: walk along it.
static inline int32_t& SlideAlongWall(CPedSpace* self) { return AT(int32_t, self, 0x2A4); }
static inline Vec4* AvoidDirection(CPedSpace* self) { return &AT(Vec4, self, 0x2AC); }

struct NearestHit {
    ColResult_t* hit;
    float distance;
};

// Measures how far the hit lies from the ped's line of movement and keeps it if it is the nearest
// so far on its side of that line.
static inline void KeepNearestOnSide(ColResult_t* hit, const Vec3* position, const Vec4* lineEnd, const Vec4* side,
                                     NearestHit* onSide, NearestHit* onOtherSide)
{
    Vec4 toHit = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toHit, &hit->point, position);
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    Segment_ClosestPoint_004DA250(&hit->point, position, lineEnd, &closest);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &closest, &hit->point);
    float distance = Vec3_Length_0060DA40(&offset);

    NearestHit* nearest = Vec3_Dot_0060D8E0(&toHit, side) < 0.0f ? onOtherSide : onSide;
    if (distance < nearest->distance) {
        nearest->distance = distance;
        nearest->hit = hit;
    }
}

// Finds, on each side of the line of movement, the hit nearest to that line. A result is left
// alone when there is no hit on its side.
// @fn 0x004A2170 void(ecx,s0,s1,s2)
extern "C" void CPedSpace_ComputeSlideDirection_004A2170(CPedSpace* self, ColResult_t** hitOnSide, ColResult_t** hitOnOtherSide,
                                                       const Vec4* direction)
{
    NearestHit onSide = {nullptr, NO_LIMIT};
    NearestHit onOtherSide = {nullptr, NO_LIMIT};

    Vec4 side;
    Vec3_Cross_0060D910(&side, direction, &g_AxisY_006B3228);
    Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&reach, direction, LOOK_AHEAD);
    const Vec3* position = &self->position;
    Vec4 lineEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&lineEnd, position, &reach);

    if (TriangleHit(self)->hitShape) {
        KeepNearestOnSide(TriangleHit(self), position, &lineEnd, &side, &onSide, &onOtherSide);
    }
    if (SphereHit(self)->hitShape) {
        KeepNearestOnSide(SphereHit(self), position, &lineEnd, &side, &onSide, &onOtherSide);
    }
    if (PedHit(self)->hitShape) {
        KeepNearestOnSide(PedHit(self), position, &lineEnd, &side, &onSide, &onOtherSide);
    }

    if (onSide.hit) {
        *hitOnSide = onSide.hit;
    }
    if (onOtherSide.hit) {
        *hitOnOtherSide = onOtherSide.hit;
    }
}

// Moves a sphere along the movement until it touches the other one. Returns 1 and gives the
// touching point and the level normal there if that is nearer than *nearest, a squared distance,
// which is then updated.
// @fn 0x004A24B0 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t CPedSpace_SweepSphereVsSphere_004A24B0(const SearchSphere_t* moving, const Vec4* movement,
                                                        const SearchSphere_t* other, float* nearest, Vec4* hitPoint,
                                                        Vec4* hitNormal)
{
    Vec4 toOther = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toOther, &other->centre, &moving->centre);
    float distance = Vec3_Length_0060DA40(&toOther);
    float radii = other->radius + moving->radius;
    float movementLength = Vec3_Length_0060DA40(movement);
    float gap = distance - radii;
    if (gap > movementLength) {
        return 0;
    }

    Vec4 direction = *movement;
    NormaliseUnlessNearlyZero(&direction);
    float along = Vec3_Dot_0060D8E0(&direction, &toOther);
    if (along <= 0.0f) {
        return 0;
    }

    float distanceSq = distance * distance;
    float alongSq = along * along;
    float missSq = distanceSq - alongSq;  // how far the line passes from the other centre
    float radiiSq = radii * radii;
    if (radiiSq <= missSq) {
        return 0;
    }
    float backSq = radiiSq - missSq;
    if (backSq < 0.0f) {
        return 0;
    }
    float back = (float)sqrt(backSq);
    float travel = along - back;
    if (travel > movementLength) {
        return 0;
    }

    // The moving centre when the spheres touch, then the touching point.
    Vec4* centre = &direction;
    Vec3ScaleAssign_00414C60(centre, travel);
    Vec3_Add_0060D800(centre, centre, &moving->centre);
    Vec3_Sub_0060D830(&toOther, &other->centre, centre);
    Vec3Normalise_0041A840(&toOther);
    Vec4 normal;
    Vec3Negate_0043E9D0(&normal, &toOther);
    Vec3ScaleAssign_00414C60(&toOther, moving->radius);
    Vec4 point;
    VectorAdd_004308D0(&point, centre, &toOther);

    Vec4* toPoint = &direction;
    Vec3_Sub_0060D830(toPoint, &point, &moving->centre);
    if (!(Vec3_Dot_0060D8E0(toPoint, movement) > 0.0f)) {
        return 0;
    }
    float pointDistanceSq = Vec3_LengthSquared_0060DA30(toPoint);
    if (!(*nearest > pointDistanceSq)) {
        return 0;
    }
    *hitPoint = point;
    hitNormal->x = normal.x;
    hitNormal->z = normal.z;
    hitNormal->w = normal.w;
    hitNormal->y = 0.0f;
    *nearest = pointDistanceSq;
    return 1;
}

// Moves a sphere along the movement until it touches the triangle, unless it moves away from its
// front. Returns 1 with the touching point and the part of the movement done by then; hitEdge
// tells whether it is an edge and not the face that is touched.
// @fn 0x004A2980 eax(s0,s1,s2,s3,s4,s5)
extern "C" int32_t CPedSpace_SweepSphereVsTriangle_004A2980(const SearchSphere_t* sphere, const Vec4* movement,
                                                          const ColTriangle_t* triangle, float* fraction, Vec4* hitPoint,
                                                          int32_t* hitEdge)
{
    *hitEdge = 0;
    if (Vec3_Dot_0060D8E0(movement, &triangle->normal) > 0.0f) {
        return 0;
    }

    float planeDistance = Triangle_PlaneDistance_004D6990(sphere, triangle);
    Vec4 contact = {0.0f, 0.0f, 0.0f, 0.0f};
    if (sphere->radius >= __builtin_fabsf(planeDistance)) {
        // It already touches the plane.
        *fraction = 0.0f;
        Vec4 toPlane = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&toPlane, &triangle->normal, planeDistance);
        Vec4 onPlane = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&onPlane, sphere, &toPlane);
        contact = onPlane;
    } else {
        // The point of the sphere that will touch the plane first.
        Vec4 toSurface = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&toSurface, &triangle->normal, sphere->radius);
        Vec4 onSurface = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&onSurface, sphere, &toSurface);
        contact = onSurface;
        if (!Ray_HitPlane_004D93F0(&contact, movement, triangle, fraction)) {
            *fraction = 1.0f;
            return 0;
        }
    }

    if ((uint8_t)Triangle_ContainsPoint_004D69C0(&contact, triangle)) {
        *hitEdge = 0;
    } else {
        // From the nearest point of the edges back against the movement to the sphere.
        *hitEdge = 1;
        Triangle_ClosestEdgePoint_004DAB50(triangle, &contact);
        Vec4 back = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&back, movement);
        Vec4 end = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Add_0060D800(&end, &contact, &back);
        if (!Ray_SphereFraction_004DA550(&contact, &end, &back, sphere, sphere->radius, fraction)) {
            return 0;
        }
    }
    *hitPoint = contact;
    return 1;
}

static inline void ClearHit(ColResult_t* hit)
{
    AT(Vec4, hit, 0x0) = {0.0f, 0.0f, 0.0f, 0.0f};
    AT(Vec4, hit, 0x10) = {0.0f, 0.0f, 0.0f, 0.0f};
    hit->triangleIndex = -1;
    hit->queryShape = nullptr;
    hit->distance = NO_LIMIT;
    hit->hitShape = nullptr;
    hit->entity = nullptr;
    hit->queryShapeType = 0;
    hit->hitShapeType = 0;
    hit->hitKind = 0;
    hit->noResponse = 0;
    hit->worldSector = nullptr;
    hit->worldAtomic = nullptr;
    hit->blocked = 0;
}

static inline float DistanceToHit(const ColResult_t* hit, const Vec3* position)
{
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &hit->point, position);
    return Vec3_Length_0060DA40(&offset);
}

static inline float OneOver(float value) { return value == 0.0f ? 0.0f : (float)(1.0 / value); }

// Looks for obstacles in the direction the ped wants to go. Returns 0 if the way is free, else 1
// with the obstacle's point and normal: the average of the nearest hits on both sides.
// @fn 0x004A36E0 eax(ecx,s0)
extern "C" int32_t CPedSpace_ResolveMove_004A36E0(CPedSpace* self, const Vec4* direction)
{
    ClearHit(TriangleHit(self));
    ClearHit(SphereHit(self));
    ClearHit(PedHit(self));
    if (!CPedSpace_SweepNearest_004A2EA0(self, direction, NavigationOf(self->ped)->m_moveDist, HitTriangleEdge(self))) {
        return 0;
    }

    ColResult_t* hitOnSide = nullptr;
    ColResult_t* hitOnOtherSide = nullptr;
    CPedSpace_ComputeSlideDirection_004A2170(self, &hitOnSide, &hitOnOtherSide, direction);

    float sideDistance = NO_LIMIT;
    float otherSideDistance = NO_LIMIT;
    if (hitOnSide) {
        sideDistance = DistanceToHit(hitOnSide, &self->position);
    }
    if (hitOnOtherSide) {
        otherSideDistance = DistanceToHit(hitOnOtherSide, &self->position);
    }

    // The original first takes the nearer point, then throws it away for the average.
    Vec4* point = ObstaclePoint(self);
    Vec4* normal = ObstacleNormal(self);
    *point = AT(Vec4, otherSideDistance < sideDistance ? hitOnOtherSide : hitOnSide, 0x0);
    *point = {0.0f, 0.0f, 0.0f, 0.0f};
    *normal = {0.0f, 0.0f, 0.0f, 0.0f};

    uint32_t count = 0;
    if (hitOnSide) {
        Vec3_Add_0060D800(point, point, &hitOnSide->point);
        Vec3_Add_0060D800(normal, normal, &hitOnSide->normal);
        count = 1;
    }
    if (hitOnOtherSide) {
        Vec3_Add_0060D800(point, point, &hitOnOtherSide->point);
        Vec3_Add_0060D800(normal, normal, &hitOnOtherSide->normal);
        count++;
    }
    Vec3_Scale_0060D860(point, point, OneOver((float)count));
    Vec3_Scale_0060D860(normal, normal, OneOver((float)count));
    return 1;
}

// Works out the direction to walk in to get around what is in the way. Returns 0, with the wanted
// direction unchanged, if nothing is.
// @fn 0x004A3AF0 eax(ecx,s0)
extern "C" int32_t CPedSpace_AvoidObstacles_004A3AF0(CPedSpace* self, const Vec4* direction)
{
    if (!CPedSpace_ResolveMove_004A36E0(self, direction)) {
        *AvoidDirection(self) = *direction;
        return 0;
    }

    float facing = Vec3_Dot_0060D8E0(direction, &TriangleHit(self)->normal);
    SlideAlongWall(self) =
        facing > -0.4f && TriangleHit(self)->hitShape && !SphereHit(self)->hitShape && !PedHit(self)->hitShape;

    if (SlideAlongWall(self)) {
        // Along the wall, whichever way is nearer to the wanted direction.
        Vec4 along = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Cross_0060D910(&along, &g_AxisY_006B3228, ObstacleNormal(self));
        if (Vec3_Dot_0060D8E0(&along, direction) < 0.0f) {
            Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
            Vec3_Negate_0060D8C0(&opposite, &along);
            along = opposite;
        }
        *AvoidDirection(self) = along;
        return 1;
    }

    // How far the obstacle lies from the line of movement decides how hard to push away from it.
    const Vec3* position = &self->position;
    const Vec4* obstacle = ObstaclePoint(self);
    Vec4 toObstacle = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toObstacle, obstacle, position);
    toObstacle.y = 0.0f;
    Vec4 side;
    Vec3_Cross_0060D910(&side, direction, &g_AxisY_006B3228);
    Vec4 reach = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&reach, direction, LOOK_AHEAD);
    Vec4 lineEnd = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&lineEnd, position, &reach);
    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    Segment_ClosestPoint_004DA250(obstacle, position, &lineEnd, &closest);
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&offset, &closest, obstacle);
    float distance = Vec3_Length_0060DA40(&offset);
    if (AVOID_DISTANCE < distance) {
        distance = AVOID_DISTANCE;
    }
    float strength = (float)(((double)AVOID_DISTANCE - distance) / (double)AVOID_DISTANCE * 2.5);

    Vec4 push;
    if (Vec3_Dot_0060D8E0(&toObstacle, &side) < 0.0f) {
        push = side;
    } else {
        Vec4 opposite = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Negate_0060D8C0(&opposite, &side);
        push = opposite;
    }
    Vec3_Scale_0060D860(&push, &push, strength);
    Vec4* result = AvoidDirection(self);
    Vec3_Add_0060D800(result, direction, &push);
    if (!Vec3IsZero_0041A300(result)) {
        ScaleToUnitLength(result);
    }
    return 1;
}

// ---- CPedSpace: navigation nodes in and out of view ----

// Delta, length and direction of the line; the direction stays as it was if the length is 0.
static inline void UpdateLine(ColLine_t* line)
{
    Vec3_Sub_0060D830(&line->Delta, &line->End, &line->Start);
    line->LengthSquared = Vec3_LengthSquared_0060DA30(&line->Delta);
    line->Length = (float)sqrt(line->LengthSquared);
    if (line->Length > 0.0f) {
        Vec3_Scale_0060D860(&line->Direction, &line->Delta, (float)(1.0 / line->Length));
    }
}

// Sorts the nodes the navigation has gathered (the first 8, without the ped's own node) by whether
// they can be seen from the viewpoint. Those behind the world or a basic entity with mesh collision
// go to list B, those behind a door or another hunter are left out, and the others go to list A.
// @fn 0x004A5190 void(ecx,s0)
extern "C" void CPedSpace_ClassifyNodes_004A5190(CPedSpace* self, const Vec4* viewpoint)
{
    // Classes of entities (bits of CTypeData::collisionMask) the line tests pass over.
    enum : uint32_t {
        SKIP_ALL_BUT_BASIC = 0xFFFFFFFE,
        SKIP_ALL_BUT_DOORS = 0xFFDBFFFF,  // hinged and sliding ones
        SKIP_ALL_BUT_HUNTERS = 0xFFFFFFEF,
    };

    CNavNodeFinder_t* finder = &AT(CNavNodeFinder_t, NavigationOf(self->ped), 0x4);
    ColLine_t line;
    ColLine_t_ColLine_t_00414A60(&line);
    AT(Vec4, &line, 0x10) = *viewpoint;
    ColLine_t_UpdateDirection_00414CD0(&line);

    StdVector<int32_t>* hiddenNodes = &AT(StdVector<int32_t>, self, 0x64);
    StdVector<int32_t>* visibleNodes = &AT(StdVector<int32_t>, self, 0x74);
    ClearWordVector(hiddenNodes);
    ClearWordVector(visibleNodes);

    // Nodes lie 1 m above the ground. With a melee weapon the line starts at eye height (1.83 m) over
    // the node's ground, else 0.25 m above the node.
    float height = CCombat_t_HasMeleeWeapon_00496050(((CAutoPed*)self->ped)->m_pAim) ? (float)((double)1.83f - 1.0) : 0.25f;

    for (uint32_t i = 1;; i++) {
        uint32_t numNodes = AT(uint32_t, finder, 0xC0);
        if (i >= (numNodes < MAX_CLASSIFIED_NODES ? numNodes : MAX_CLASSIFIED_NODES)) {
            break;
        }
        const GraphNode_t* node = (&AT(GraphNode_t*, finder, 0x40))[i];
        AT(Vec4, &line, 0x0) = AT(const Vec4, node, 0x0);
        UpdateLine(&line);
        line.Start.y += height;
        UpdateLine(&line);

        if (ColLine_t_TestAll_004D63A0(&line, SKIP_ALL_BUT_BASIC, 1, 0, 0, 0)) {
            VectorPushBack4_004ACA20(hiddenNodes, &i);
        } else if (!ColLine_t_TestEntities_004D5F80(&line, SKIP_ALL_BUT_DOORS, 1, 1, 0)) {
            MarkIgnoreEntity_004D1040(self->ped);
            if (!ColLine_t_TestEntities_004D5F80(&line, SKIP_ALL_BUT_HUNTERS, 1, 1, 1)) {
                VectorPushBack4_004ACA20(visibleNodes, &i);
            }
            PopIgnoreEntity_004D1030();
        }
    }
    self->nodeSearchDistance = (float)((double)g_GameTimeMs_006ECE6C / 1000.0);  // a time in seconds, despite the name
}

// ---- CRelativePerception_t ----

// Distance and direction from the ped to its target and the angles that go with them, in degrees:
// how far each looks away from the other, how far the ped's head does, and where each is moving.
// Negative angles are on the other side. Leaves the angles alone when both are at the same place.
// @fn 0x004A6EA0 void(ecx)
extern "C" void CRelativePerception_t_ComputeAngles_004A6EA0(CRelativePerception_t* self)
{
    const CPed* target = (const CPed*)self->target;
    const CPed* ped = (const CPed*)self->ped;
    Vec4 targetForward = *FrameRow(target, 2);
    Vec4 pedForward = *FrameRow(ped, 2);
    Vec4 targetRight = *FrameRow(target, 0);
    Vec4 pedRight = *FrameRow(ped, 0);
    Vec4 targetVelocity = AT(const Vec4, target, 0x344);
    Vec4 pedVelocity = AT(const Vec4, ped, 0x344);

    Vec4* offset = &AT(Vec4, self, 0x2C);
    Vec4* direction = &AT(Vec4, self, 0x3C);
    Vec3_Sub_0060D830(offset, FrameRow(target, 3), FrameRow(ped, 3));
    float distanceSq = Vec3_LengthSquared_0060DA30(offset);
    self->distanceSquared = distanceSq;
    self->distance = (float)sqrt(distanceSq);
    *direction = *offset;
    if (Vec3_LengthSquared_0060DA30(direction) == 0.0f) {
        return;
    }
    if (!Vec3IsZero_0041A300(direction)) {
        ScaleToUnitLength(direction);
    }
    Vec4 toPed = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&toPed, direction);
    Vec4 toTarget = *direction;

    self->angleToTarget = AngleBetweenVectorsDeg_00422760(&toPed, &targetForward);
    if (Vec3_Dot_0060D8E0(&toPed, &targetRight) < 0.0f) {
        self->angleToTarget = -self->angleToTarget;
    }
    self->angleFromTarget = AngleBetweenVectorsDeg_00422760(&toTarget, &pedForward);
    if (Vec3_Dot_0060D8E0(&toTarget, &pedRight) < 0.0f) {
        self->angleFromTarget = -self->angleFromTarget;
    }

    float& headAngle = AT(float, self, 0x20);
    headAngle = 0.0f;
    const CPedHead* head = ((const CPed*)self->ped)->head;
    if (head) {
        headAngle = (float)(180.0 - AngleBetweenVectorsDeg_00422760(&toTarget, FrameRow(head, 2)));
    }

    Vec4 side;
    if (Vec3_LengthSquared_0060DA30(&targetVelocity) > 0.0f) {
        NormaliseUnlessNearlyZero(&targetVelocity);
        Vec3_Cross_0060D910(&side, &g_AxisY_006B3228, &targetVelocity);
        self->velocityAngle = AngleBetweenVectorsDeg_00422760(&toPed, &targetVelocity);
        if (Vec3_Dot_0060D8E0(&toPed, &side) < 0.0f) {
            self->velocityAngle = -self->velocityAngle;
        }
    } else {
        self->velocityAngle = NO_ANGLE;
    }

    if (Vec3_LengthSquared_0060DA30(&pedVelocity) > 0.0f) {
        NormaliseUnlessNearlyZero(&pedVelocity);
        Vec3_Cross_0060D910(&side, &g_AxisY_006B3228, &pedVelocity);
        self->targetVelocityAngle = AngleBetweenVectorsDeg_00422760(&toTarget, &pedVelocity);
        // The original takes the sign from the direction to the ped here too, not to the target.
        if (Vec3_Dot_0060D8E0(&toPed, &side) < 0.0f) {
            self->targetVelocityAngle = -self->targetVelocityAngle;
        }
    } else {
        self->targetVelocityAngle = NO_ANGLE;
    }
}
