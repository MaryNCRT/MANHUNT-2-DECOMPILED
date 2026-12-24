// Shapes against single triangles (lines, swept spheres, spheres, cylinders), the averaged sphere
// contact, and an entity's spheres and lines against another entity's mesh.
//
// Triangles know their plane and the axis they face most (ColTriangle_t::dominantAxis), so
// "is this point of the plane inside" is a 2D test. Distances in results are mostly squared.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/CEntity.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColCylinder_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"
#include "mh2/classes/SearchSphere_t.h"

static const float NO_HIT_DISTANCE = 3.4028234663852886e+38f;  // FLT_MAX
static const float FAR_AWAY = 10000000.0f;
static const float NEARLY_ZERO = 1e-5f;
static const float CYLINDER_SEARCH_PRECISION = 0.0005f;
static const uint32_t MAX_CONTACTS = 80;

enum {
    SHAPE_SPHERE = 1,
    SHAPE_TRIANGLE = 2,
    SHAPE_LINE = 6,
    SHAPE_IGNORED = 0xC,
    HIT_KIND_ENTITY = 8,
    ENTITY_MESH_COLLISION = 8,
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

extern "C" {
// Contact lists: arrays of pointers to preallocated results, and how many are in use
extern ColResult_t** g_SphereContacts_00705140;
extern ColResult_t** g_MeshContacts_0070525C;
extern uint32_t g_MeshContactCount_00705260;
extern ColResult_t g_AveragedSphereContact_007051B0;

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
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* a, float scale);
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* value);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0057F450 void(ecx,s0,s1:b)
void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general);

// @abi 0x004D6990 st0(s0,s1)
float Triangle_PlaneDistance_004D6990(const Vec4* point, const ColTriangle_t* triangle);
// @abi 0x004D69C0 eax(s0,s1)
int32_t Triangle_ContainsPoint_004D69C0(const Vec4* point, const ColTriangle_t* triangle);
// @abi 0x00415CF0 eax(ecx,s0,s1)
ColLine_t* ColLine_t_ColLine_t_00415CF0(ColLine_t* self, const Vec3* start, const Vec3* end);
// @abi 0x00414A60 eax(ecx)
ColLine_t* ColLine_t_ColLine_t_00414A60(ColLine_t* self);
// @abi 0x00414CD0 void(ecx)
void ColLine_t_UpdateDirection_00414CD0(ColLine_t* self);
// @abi 0x0043EA00 eax(ecx,s0,s1)
SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius);
// @abi 0x004DEB10 eax(ecx)
void* ColResult_t_Constructor_004DEB10(ColResult_t* self);
// @abi 0x004945B0 eax(ecx,s0)
ColResult_t* CopyStruct54_004945B0(ColResult_t* self, ColResult_t* other);
// @abi 0x0041F086 eax(s0,s1,s2,s3)
int32_t Sphere_HitTriangle_0041F086(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance);
// @abi 0x004D8540 eax(s0,s1)
int32_t Sphere_TestSphere_004D8540(const ColSphere_t* a, const ColSphere_t* b);

// @abi 0x00434A82 eax()
uint32_t GetSphereContactCount_00434A82();
// @abi 0x004DB590 eax()
int32_t HasSphereContacts_004DB590();
// @abi 0x004DB020 eax(ecx,s0)
ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);
// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DCDC0 eax(ecx,s0,s1,s2)
int32_t ColMesh_t_HitLine_004DCDC0(ColMesh_t* self, ColLine_t* line, ColResult_t* result, float* distance);
// @abi 0x004DCD20 eax(ecx,s0,s1,s2)
int32_t ColMesh_t_HitSphere_004DCD20(ColMesh_t* self, ColSphere_t* sphere, ColResult_t* result, float* distance);
}

// Vectors here take 16 bytes and are copied whole, the unused fourth word included.
static inline Vec4& Whole(Vec3& v)
{
    return *(Vec4*)&v;
}

static inline bool IsNearlyZero(const Vec3& v)
{
    return (float)fabs(v.x) <= NEARLY_ZERO && (float)fabs(v.y) <= NEARLY_ZERO && (float)fabs(v.z) <= NEARLY_ZERO;
}

// Whether a point of the triangle's plane lies inside the triangle. Drops the dominant axis and
// orders the corners by the side the triangle faces, so one winding fits all.
static inline bool IsPlanePointInside(const Vec4& point, const ColTriangle_t* triangle)
{
    // The original leaves these unset for an axis above 5, which triangles never have.
    float pu = 0.0f, pv = 0.0f;
    float au = 0.0f, av = 0.0f;
    float bu = 0.0f, bv = 0.0f;
    float cu = 0.0f, cv = 0.0f;
    const Vec3* a = triangle->v0;
    const Vec3* b = triangle->v1;
    const Vec3* c = triangle->v2;

    switch (triangle->dominantAxis) {
    case AXIS_X_NEGATIVE:
    case AXIS_Y_NEGATIVE:
    case AXIS_OTHER:
        b = triangle->v2;
        c = triangle->v1;
        break;
    }

    switch (triangle->dominantAxis) {
    case AXIS_X_POSITIVE:
    case AXIS_X_NEGATIVE:
        au = a->y, av = a->z;
        bu = b->y, bv = b->z;
        cu = c->y, cv = c->z;
        pu = point.y, pv = point.z;
        break;
    case AXIS_Y_POSITIVE:
    case AXIS_Y_NEGATIVE:
        au = a->z, av = a->x;
        bu = b->z, bv = b->x;
        cu = c->z, cv = c->x;
        pu = point.z, pv = point.x;
        break;
    case AXIS_Z_POSITIVE:
    case AXIS_OTHER:
        au = a->x, av = a->y;
        bu = b->x, bv = b->y;
        cu = c->x, cv = c->y;
        pu = point.x, pv = point.y;
        break;
    }

    double fromAu = (double)pu - au;
    double fromAv = (double)pv - av;
    if (((double)cu - au) * fromAv - ((double)cv - av) * fromAu < 0.0) {
        return false;
    }
    if (((double)bu - au) * fromAv - ((double)bv - av) * fromAu > 0.0) {
        return false;
    }
    if (((double)bu - cu) * ((double)pv - cv) - ((double)pu - cu) * ((double)bv - cv) < 0.0) {
        return false;
    }
    return true;
}

// Whether the line goes through the triangle.
// @fn 0x004D89C0 eax(s0,s1)
extern "C" int32_t Line_TestTriangle_004D89C0(ColLine_t* line, ColTriangle_t* triangle)
{
    const Vec3& normal = triangle->normal;
    float startDistance = Vec3_Dot_0060D8E0(&normal, &line->Start);
    float startSide = (float)((double)startDistance - triangle->planeD);
    float endDistance = Vec3_Dot_0060D8E0(&normal, &line->End);
    float endSide = (float)((double)endDistance - triangle->planeD);
    if (!((double)endSide * startSide <= 0.0)) {
        return 0;  // both ends on the same side
    }

    // Unlike Line_HitTriangle, a line lying in the plane divides by zero here.
    float t = (float)(((double)triangle->planeD - (double)line->Start.x * normal.x - (double)line->Start.y * normal.y
                       - (double)line->Start.z * normal.z)
                      / ((double)line->Delta.x * normal.x + (double)line->Delta.y * normal.y
                         + (double)line->Delta.z * normal.z));
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &line->Delta, t);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &line->Start, &offset);
    return IsPlanePointInside(point, triangle);
}

// Finds where the line goes through the triangle. Counts only when that is nearer to the start
// of the line than `distance` (squared), which it then lowers.
// @fn 0x004D8D40 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitTriangle_004D8D40(ColLine_t* line, ColTriangle_t* triangle, ColResult_t* result, float* distance)
{
    const Vec3& normal = triangle->normal;
    float startDistance = Vec3_Dot_0060D8E0(&normal, &line->Start);
    float startSide = (float)((double)startDistance - triangle->planeD);
    float endDistance = Vec3_Dot_0060D8E0(&normal, &line->End);
    float endSide = (float)((double)endDistance - triangle->planeD);
    if (!((double)endSide * startSide <= 0.0)) {
        return 0;  // both ends on the same side
    }

    float slope = (float)((double)line->Delta.x * normal.x + (double)line->Delta.y * normal.y
                          + (double)line->Delta.z * normal.z);
    float t = 0.5f;  // the line lies in the plane: take its middle
    if (slope != 0.0f) {
        t = (float)(((double)triangle->planeD - (double)line->Start.x * normal.x - (double)line->Start.y * normal.y
                     - (double)line->Start.z * normal.z)
                    / slope);
    }
    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&offset, &line->Delta, t);
    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&point, &line->Start, &offset);
    if (!IsPlanePointInside(point, triangle)) {
        return 0;
    }

    // The same point again, this time from the distances of the two ends to the plane.
    float startHeight = (float)fabs(startSide);
    float endHeight = (float)fabs(endSide);
    float bothHeights = (float)((double)endHeight + startHeight);
    float fraction = 0.5f;
    if (bothHeights != 0.0f) {
        fraction = (float)((double)startHeight / bothHeights);
    }
    Vec4 toHit;
    VectorScale_00430900(&toHit, &line->Delta, fraction);
    float hitDistance = Vec3_LengthSquared_0060DA30(&toHit);
    if (!(*distance > hitDistance)) {
        return 0;
    }
    result->queryShapeType = SHAPE_LINE;
    result->hitShapeType = SHAPE_TRIANGLE;
    Vec4_t_Set_00414BF0(&result->normal, &normal);
    Vec3_Add_0060D800(&result->point, &toHit, &line->Start);
    *distance = hitDistance;
    return 1;
}

// Squared distance between the path of a moving point (centre, along sweep) and a triangle edge:
// the closest points of two line segments. Both parameters stay fractions until the end.
// @fn 0x004D94D0 st0(s0,s1,s2,s3,s4)
extern "C" float SweptSphere_HitEdge_004D94D0(const Vec4* centre, const Vec3* edgeStart, const Vec3* edgeEnd, const Vec4* sweep, float sweepLengthSq)
{
    Vec4 edge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&edge, edgeEnd, edgeStart);
    Vec4 toCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&toCentre, centre, edgeStart);

    float sweepDotEdge = Vec3_Dot_0060D8E0(sweep, &edge);
    float edgeLengthSq = Vec3_Dot_0060D8E0(&edge, &edge);
    float sweepDotCentre = Vec3_Dot_0060D8E0(sweep, &toCentre);
    float edgeDotCentre = Vec3_Dot_0060D8E0(&edge, &toCentre);

    // Closest points of the two endless lines, the one on the sweep kept within it
    float sweepBottom = (float)((double)edgeLengthSq * sweepLengthSq - (double)sweepDotEdge * sweepDotEdge);
    float edgeBottom = sweepBottom;
    float sweepTop;
    float edgeTop;
    if (sweepBottom < NEARLY_ZERO) {  // parallel
        sweepTop = 0.0f;
        sweepBottom = 1.0f;
        edgeTop = edgeDotCentre;
        edgeBottom = edgeLengthSq;
    } else {
        sweepTop = (float)((double)edgeDotCentre * sweepDotEdge - (double)sweepDotCentre * edgeLengthSq);
        edgeTop = (float)((double)edgeDotCentre * sweepLengthSq - (double)sweepDotCentre * sweepDotEdge);
        if (sweepTop < 0.0f) {
            sweepTop = 0.0f;
            edgeTop = edgeDotCentre;
            edgeBottom = edgeLengthSq;
        } else if (sweepTop > sweepBottom) {
            sweepTop = sweepBottom;
            edgeTop = (float)((double)edgeDotCentre + sweepDotEdge);
            edgeBottom = edgeLengthSq;
        }
    }

    // Beyond an end of the edge: take that end and find the closest point of the sweep to it
    bool isPastEnd = false;
    float sweepAtEnd = 0.0f;
    if (edgeTop < 0.0f) {
        edgeTop = 0.0f;
        sweepAtEnd = -sweepDotCentre;
        isPastEnd = true;
    } else if (edgeBottom < edgeTop) {
        edgeTop = edgeBottom;
        sweepAtEnd = (float)((double)sweepDotEdge - sweepDotCentre);
        isPastEnd = true;
    }
    if (isPastEnd) {
        if (sweepAtEnd < 0.0f) {
            sweepTop = 0.0f;
        } else if (sweepAtEnd > sweepLengthSq) {
            sweepTop = sweepBottom;
        } else {
            sweepTop = sweepAtEnd;
            sweepBottom = sweepLengthSq;
        }
    }

    float sweepFraction = 0.0f;
    if (!((float)fabs(sweepTop) < NEARLY_ZERO)) {
        sweepFraction = (float)((double)sweepTop / sweepBottom);
    }
    float edgeFraction = 0.0f;
    if (!((float)fabs(edgeTop) < NEARLY_ZERO)) {
        edgeFraction = (float)((double)edgeTop / edgeBottom);
    }

    Vec4 alongEdge = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&alongEdge, &edge, edgeFraction);
    Vec4 alongSweep = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&alongSweep, sweep, sweepFraction);
    Vec4 onSweep = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&onSweep, &toCentre, &alongSweep);
    Vec4 between = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&between, &onSweep, &alongEdge);
    return Vec3_LengthSquared_0060DA30(&between);
}

// Whether a sphere moving along `sweep` touches the triangle: first where it meets the plane,
// then its path against the three edges.
// @fn 0x004D97F0 al(s0,s1,s2)
extern "C" bool SweptSphere_HitTriangle_004D97F0(ColSphere_t* sphere, const Vec4* sweep, ColTriangle_t* triangle)
{
    Vec4 centre = Whole(sphere->centre);
    Vec4 normal = Whole(triangle->normal);  // w is planeD
    Vec4 contact = {0.0f, 0.0f, 0.0f, 0.0f};
    float planeDistance = Triangle_PlaneDistance_004D6990(&centre, triangle);
    float radius = sphere->radius;

    if (radius < (float)fabs(planeDistance)) {
        // Not at the plane yet: move the sphere's nearest point to it along the sweep.
        Vec4 toSurface = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&toSurface, &normal, radius);
        Vec4 surfacePoint = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&surfacePoint, &centre, &toSurface);
        contact = surfacePoint;

        Vec4 toCorner = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&toCorner, triangle->v0, &contact);
        float remaining = Vec3_Dot_0060D8E0(&toCorner, &normal);
        if (remaining > 0.0f) {
            return false;  // behind the triangle
        }
        float speed = Vec3_Dot_0060D8E0(sweep, &normal);
        if (speed >= remaining) {
            return false;  // does not get there within this sweep
        }
        Vec4 travelled = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&travelled, sweep, (float)((double)remaining / speed));
        Vec3_Add_0060D800(&contact, &contact, &travelled);
    } else {
        // Already touches the plane.
        Vec4 toPlane = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Scale_0060D860(&toPlane, &normal, planeDistance);
        Vec4 planePoint = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec3_Sub_0060D830(&planePoint, &centre, &toPlane);
        contact = planePoint;
    }

    // The original looks only at the low byte of the result.
    if ((uint8_t)Triangle_ContainsPoint_004D69C0(&contact, triangle)) {
        return true;
    }

    float sweepLengthSq = Vec3_LengthSquared_0060DA30(sweep);
    float radiusSq = (float)((double)radius * radius);
    return radiusSq > SweptSphere_HitEdge_004D94D0(&centre, triangle->v0, triangle->v1, sweep, sweepLengthSq)
        || radiusSq > SweptSphere_HitEdge_004D94D0(&centre, triangle->v2, triangle->v1, sweep, sweepLengthSq)
        || radiusSq > SweptSphere_HitEdge_004D94D0(&centre, triangle->v0, triangle->v2, sweep, sweepLengthSq);
}

// For a sphere that moves further than its radius in a frame: tests the line its centre
// travelled first, so it cannot jump through the triangle. On a line hit the sphere is put just
// behind the hit point for the normal sphere test, and put back afterwards.
// @fn 0x0041EE27 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitTriangleFast_0041EE27(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result, float* distance)
{
    ColLine_t path;
    ColLine_t_ColLine_t_00415CF0(&path, &sphere->prevCentre, &sphere->centre);
    float lineDistance = *distance;
    if (!Line_HitTriangle_004D8D40(&path, triangle, result, &lineDistance)) {
        return Sphere_HitTriangle_0041F086(sphere, triangle, result, distance);
    }

    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};  // from the centre to the hit point
    result->queryShape = sphere;
    result->queryShapeType = SHAPE_SPHERE;
    Vec3_Sub_0060D830(&direction, &result->point, &sphere->centre);
    float length = Vec3_Length_0060DA40(&direction);
    if (length == 0.0f) {
        direction = Whole(result->normal);
    } else if (!IsNearlyZero(*(Vec3*)&direction)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&direction));
        Vec3_Scale_0060D860(&direction, &direction, inverseLength);
    }

    Vec4 toSurface = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toSurface, &direction, sphere->radius);
    Vec4 contact = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&contact, &sphere->centre, &toSurface);

    Vec4 savedCentre = Whole(sphere->centre);
    Vec4 linePoint = Whole(result->point);
    float moveBy = (float)(sphere->radius * 0.5 + length);
    Vec4 move = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&move, &direction, moveBy);
    Vec4 movedCentre = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&movedCentre, &sphere->centre, &move);
    Whole(sphere->centre) = movedCentre;

    if (!Sphere_HitTriangle_0041F086(sphere, triangle, result, distance)) {
        Whole(sphere->centre) = savedCentre;
        return 0;
    }
    Whole(result->point) = contact;
    result->hitShape = triangle;
    result->hitShapeType = SHAPE_TRIANGLE;
    Whole(sphere->centre) = savedCentre;

    // Hits made while passing through get a negative distance, so they win from ordinary ones.
    Vec3_Sub_0060D830(&savedCentre, &savedCentre, &linePoint);
    float passedDistance = (float)-(double)Vec3_LengthSquared_0060DA30(&savedCentre);
    if (*distance > passedDistance) {
        *distance = passedDistance;
    }
    return 1;
}

// Finds how high a sphere at the foot of an upright cylinder must be to stand clear of the
// triangle, by halving a range of 1 unit. Fills only the point of the result.
// @fn 0x004DA8F0 eax(s0,s1,s2)
extern "C" int32_t Cylinder_HitTriangle_004DA8F0(ColTriangle_t* triangle, ColCylinder_t* cylinder, ColResult_t* result)
{
    ColResult_t hit;
    ColResult_t_Constructor_004DEB10(&hit);
    float distance = FAR_AWAY;

    float touching = (float)((double)cylinder->centre.y - cylinder->height * 0.5 + cylinder->radius * 0.5);
    float clear = (float)(touching + 1.0);
    Vec4 centre = {cylinder->centre.x, touching, cylinder->centre.z, 0.0f};
    SearchSphere_t foot;
    SearchSphere_t_Constructor_0043EA00(&foot, &centre, cylinder->radius);
    if (!Sphere_HitTriangle_0041F086((ColSphere_t*)&foot, triangle, &hit, &distance)) {
        return 0;
    }

    bool goDown = true;
    centre.y = clear;
    float range = (float)((double)clear - touching);
    while (range > CYLINDER_SEARCH_PRECISION) {
        distance = FAR_AWAY;
        range = (float)((double)clear - touching);
        if (goDown) {
            centre.y = (float)(centre.y - range * 0.5);
        } else {
            centre.y = (float)(centre.y + range * 0.5);
        }
        foot.radius = cylinder->radius;
        foot.radiusSq = (float)((double)foot.radius * foot.radius);
        Whole(foot.centre) = centre;
        if (Sphere_HitTriangle_0041F086((ColSphere_t*)&foot, triangle, &hit, &distance)) {
            touching = centre.y;
            goDown = false;
        } else {
            clear = centre.y;
            goDown = true;
        }
    }

    // The lowest point of the last sphere tried
    Vec4 down = {0.0f, -1.0f, 0.0f, 0.0f};
    Vec4 toBottom = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&toBottom, &down, cylinder->radius);
    Vec4 bottom = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&bottom, &foot.centre, &toBottom);
    Whole(result->point) = bottom;
    return 1;
}

static inline float InverseOrZero(float value)
{
    return value == 0.0f ? 0.0f : (float)(1.0 / value);
}

// Works out one contact from all sphere contacts that push back: the mean of their points and
// normals, with everything else copied from the first of them.
// @fn 0x004DBAC0 void()
extern "C" void AverageSphereContacts_004DBAC0()
{
    ColResult_t& average = g_AveragedSphereContact_007051B0;
    Whole(average.point) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    Whole(average.normal) = Vec4{0.0f, 0.0f, 0.0f, 0.0f};
    average.distance = NO_HIT_DISTANCE;
    average.queryShape = nullptr;
    average.hitShape = nullptr;
    average.entity = nullptr;
    average.queryShapeType = 0;
    average.hitShapeType = 0;
    average.hitKind = 0;
    average.noResponse = 0;
    average.worldSector = nullptr;
    average.triangleIndex = -1;
    average.worldAtomic = nullptr;
    average.blocked = 0;

    uint32_t count = GetSphereContactCount_00434A82();
    if (!HasSphereContacts_004DB590()) {
        return;
    }

    Vec4 point = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 normal = {0.0f, 0.0f, 0.0f, 0.0f};
    uint32_t used = 0;
    for (uint32_t i = 0; i < count; i++) {
        ColResult_t* contact = g_SphereContacts_00705140[i];
        // Despite its name the field is set on contacts with the world and with solid entities (?).
        if (contact->hitShapeType == SHAPE_IGNORED || !contact->noResponse) {
            continue;
        }
        Vec3_Add_0060D800(&point, &point, &contact->point);
        Vec3_Add_0060D800(&normal, &normal, &g_SphereContacts_00705140[i]->normal);
        if (used == 0) {
            CopyStruct54_004945B0(&average, g_SphereContacts_00705140[i]);
        }
        used++;
    }
    if (used == 0) {
        return;
    }

    float total = (float)used;
    Vec3_Scale_0060D860(&point, &point, InverseOrZero(total));
    Vec3_Scale_0060D860(&normal, &normal, InverseOrZero(total));
    Whole(average.point) = point;
    Whole(average.normal) = normal;
    if (IsNearlyZero(average.normal)) {
        // The normals cancel out: take the one of the first contact, whatever that is.
        Whole(average.normal) = Whole(g_SphereContacts_00705140[0]->normal);
    }
    if (!IsNearlyZero(average.normal)) {
        float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(&average.normal));
        Vec3_Scale_0060D860(&average.normal, &average.normal, inverseLength);
    }
}

// Fills in the entity side of a mesh contact and keeps it. False when the list is full.
static inline bool KeepMeshContact(ColResult_t* contact, CEntity* entity)
{
    contact->entity = entity;
    contact->hitKind = HIT_KIND_ENTITY;
    contact->noResponse = (entity->flags & ENTITY_MESH_COLLISION) == ENTITY_MESH_COLLISION;
    // Lets the count reach MAX_CONTACTS; a later call then uses the entry past the end (original bug).
    if (g_MeshContactCount_00705260 > MAX_CONTACTS - 1) {
        return false;
    }
    g_MeshContactCount_00705260++;
    return true;
}

static inline void ContactToWorld(ColResult_t* contact, const Matrix* matrix)
{
    Vec3_TransformBy_00580410(&Whole(contact->point), &Whole(contact->point), matrix);
    Vec3_RotateBy_00580390(&Whole(contact->normal), &Whole(contact->normal), matrix);
}

// Tests the collision lines and spheres of an entity against a mesh and adds what they hit to
// the mesh contacts. `matrix` places the mesh in the world; null when its vertices already are
// world positions. Spheres outside `bounds` are passed over. True when there are any mesh
// contacts, those from earlier calls included.
// @fn 0x004DCF70 eax(ecx,s0,s1,s2)
extern "C" int32_t CollideEntityWithMesh_004DCF70(ColMesh_t* self, CEntity* entity, ColSphere_t* bounds, const Matrix* matrix)
{
    ColArchetype_t* shapes = ((CColData*)entity->collisionObject)->instance;
    ColSphereList_t* spheres = shapes->spheres;
    ColLineList_t* lines = shapes->lines;
    float distance = NO_HIT_DISTANCE;

    if (matrix) {
        const float* position = matrix->m[3];
        Matrix toMesh = {};
        toMesh.m[3][3] = 1.0f;
        Matrix_Invert_0057F450(&toMesh, matrix, false);

        if (lines) {
            ColLine_t local;
            ColLine_t_ColLine_t_00414A60(&local);
            for (uint32_t i = 0; i < lines->count; i++) {
                ColLine_t* line = ColLineList_t_GetLine_004DB020(lines, i);
                Vec3_Sub_0060D830(&local.Start, &line->Start, position);
                Vec3_Sub_0060D830(&local.End, &line->End, position);
                Vec3_RotateBy_00580390(&Whole(local.Start), &Whole(local.Start), &toMesh);
                Vec3_RotateBy_00580390(&Whole(local.End), &Whole(local.End), &toMesh);
                ColLine_t_UpdateDirection_00414CD0(&local);

                ColResult_t* contact = g_MeshContacts_0070525C[g_MeshContactCount_00705260];
                distance = NO_HIT_DISTANCE;
                if (ColMesh_t_HitLine_004DCDC0(self, &local, contact, &distance)) {
                    ContactToWorld(contact, matrix);
                    if (!KeepMeshContact(contact, entity)) {
                        break;
                    }
                }
            }
        }

        if (spheres) {
            ColSphere_t local = {};
            for (uint32_t i = 0; i < spheres->count; i++) {
                ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(spheres, i);
                local.radius = sphere->radius;
                local.radiusSq = (float)((double)local.radius * local.radius);
                Vec3_Sub_0060D830(&local.centre, &sphere->centre, position);
                Vec3_Sub_0060D830(&local.prevCentre, &sphere->prevCentre, position);
                Vec3_RotateBy_00580390(&Whole(local.centre), &Whole(local.centre), &toMesh);
                Vec3_RotateBy_00580390(&Whole(local.prevCentre), &Whole(local.prevCentre), &toMesh);

                ColResult_t* contact = g_MeshContacts_0070525C[g_MeshContactCount_00705260];
                distance = NO_HIT_DISTANCE;
                if (Sphere_TestSphere_004D8540(sphere, bounds)
                    && ColMesh_t_HitSphere_004DCD20(self, &local, contact, &distance)) {
                    ContactToWorld(contact, matrix);
                    if (!KeepMeshContact(contact, entity)) {
                        break;
                    }
                }
            }
        }
    } else {
        if (lines) {
            for (uint32_t i = 0; i < lines->count; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[g_MeshContactCount_00705260];
                distance = NO_HIT_DISTANCE;
                ColLine_t* line = ColLineList_t_GetLine_004DB020(lines, i);
                if (ColMesh_t_HitLine_004DCDC0(self, line, contact, &distance) && !KeepMeshContact(contact, entity)) {
                    break;
                }
            }
        }

        if (spheres) {
            for (uint32_t i = 0; i < spheres->count; i++) {
                ColResult_t* contact = g_MeshContacts_0070525C[g_MeshContactCount_00705260];
                distance = NO_HIT_DISTANCE;
                if (!Sphere_TestSphere_004D8540(bounds, ColSphereList_t_GetSphere_004DB640(spheres, i))) {
                    continue;
                }
                ColSphere_t* sphere = ColSphereList_t_GetSphere_004DB640(spheres, i);
                if (ColMesh_t_HitSphere_004DCD20(self, sphere, contact, &distance) && !KeepMeshContact(contact, entity)) {
                    break;
                }
            }
        }
    }
    return g_MeshContactCount_00705260 != 0;
}
