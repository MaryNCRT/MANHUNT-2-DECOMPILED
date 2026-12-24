// Collision primitives: line against box, line against triangle, sphere against triangle.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/types.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColSphere_t.h"

// An axis-aligned box as the world sectors store it: two padded corners.
struct SectorBounds {
    Vec4 min;
    Vec4 max;
};
MH2_SIZE(SectorBounds, 32);

extern "C" {
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const Vec4* v);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const Vec4* a, const Vec4* b);
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const Vec4* v, float scale);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const Vec4* a, const Vec4* b);
}

static const float kEpsilon = 1e-5f;

static float Abs(float value)
{
    return (float)fabs(value);
}

static bool IsBetween(float value, float low, float high)
{
    return low <= value && high >= value;
}

static bool IsInsideBox(const Vec4& point, const SectorBounds& box)
{
    return IsBetween(point.x, box.min.x, box.max.x)
        && IsBetween(point.y, box.min.y, box.max.y)
        && IsBetween(point.z, box.min.z, box.max.z);
}

// True when both ends of the line are beyond the same side of the box on one axis.
static bool IsBeyondOneSide(float start, float end, float low, float high)
{
    return (low > start && low > end) || (high < start && high < end);
}

static float Interpolate(float from, float to, float t)
{
    return (float)(((double)to - from) * t + from);
}

// Whether the line passes through one face of the box. The distances are those of the line's two
// ends from the face's plane; u and v are the two axes that lie in the plane.
static bool CrossesFace(const ColLine_t* line, const SectorBounds* box, float startDistance, float endDistance,
                        float Vec4::*u, float Vec4::*v)
{
    if (!((double)startDistance * endDistance < 0.0)) {
        return false;
    }
    const Vec4& start = AT(Vec4, line, 0x0);
    const Vec4& end = AT(Vec4, line, 0x10);
    float t = (float)(startDistance / ((double)startDistance - endDistance));
    float hitU = Interpolate(start.*u, end.*u, t);
    float hitV = Interpolate(start.*v, end.*v, t);
    return IsBetween(hitU, box->min.*u, box->max.*u) && IsBetween(hitV, box->min.*v, box->max.*v);
}

// Whether a line segment touches an axis-aligned box: an end is inside, or it goes through a face.
// @fn 0x005CC6E0 al(s0,s1)
extern "C" bool LineIntersectsBox_005CC6E0(const ColLine_t* line, const SectorBounds* box)
{
    const Vec4& start = AT(Vec4, line, 0x0);
    const Vec4& end = AT(Vec4, line, 0x10);
    const Vec4& low = box->min;
    const Vec4& high = box->max;

    if (IsInsideBox(start, *box) || IsInsideBox(end, *box)) {
        return true;
    }
    if (IsBeyondOneSide(start.x, end.x, low.x, high.x)
        || IsBeyondOneSide(start.y, end.y, low.y, high.y)
        || IsBeyondOneSide(start.z, end.z, low.z, high.z)) {
        return false;
    }
    return CrossesFace(line, box, low.x - start.x, low.x - end.x, &Vec4::y, &Vec4::z)
        || CrossesFace(line, box, low.y - start.y, low.y - end.y, &Vec4::x, &Vec4::z)
        || CrossesFace(line, box, low.z - start.z, low.z - end.z, &Vec4::x, &Vec4::y)
        || CrossesFace(line, box, start.x - high.x, end.x - high.x, &Vec4::y, &Vec4::z)
        || CrossesFace(line, box, start.y - high.y, end.y - high.y, &Vec4::x, &Vec4::z)
        || CrossesFace(line, box, start.z - high.z, end.z - high.z, &Vec4::x, &Vec4::y);
}

// Makes the normal unit length, unless it is as good as zero.
static void NormaliseUnlessZero(Vec4* normal)
{
    if (Abs(normal->x) <= kEpsilon && Abs(normal->y) <= kEpsilon && Abs(normal->z) <= kEpsilon) {
        return;
    }
    float inverseLength = (float)(1.0 / Vec3_Length_0060DA40(normal));
    Vec3_Scale_0060D860(normal, normal, inverseLength);
}

// Which side of the 2D edge from -> to the point is on.
static double EdgeSide(const Vec2& from, const Vec2& to, const Vec2& point)
{
    return ((double)to.x - from.x) * ((double)point.y - from.y)
         - ((double)to.y - from.y) * ((double)point.x - from.x);
}

// Whether a line segment goes through a triangle. Gives the point where it does, the triangle's normal
// ((v1 - v0) x (v2 - v0)), and how far along the line the point is (0 to 1).
// @fn 0x0060DBE0 eax(esi,ebx,edi,s0,s1,s2,s3)
extern "C" int32_t Line_IntersectTriangle_0060DBE0(const Vec4* v0, const Vec4* v1, const Vec4* v2, const ColLine_t* line,
                                                   Vec4* outPoint, Vec4* outNormal, float* outFraction)
{
    const Vec4* start = &AT(Vec4, line, 0x0);
    const Vec4* end = &AT(Vec4, line, 0x10);

    Vec4 toV1 = {};
    Vec3_Sub_0060D830(&toV1, v1, v0);
    Vec4 toV2 = {};
    Vec3_Sub_0060D830(&toV2, v2, v0);
    Vec4 normal = {};
    Vec3_Cross_0060D910(&normal, &toV2, &toV1);
    NormaliseUnlessZero(&normal);

    // `normal` is the reverse of the one given out. The two ends must be on different sides of the triangle's plane.
    float planeDistance = Vec3_Dot_0060D8E0(v0, &normal);
    float startDistance = Vec3_Dot_0060D8E0(start, &normal) - planeDistance;
    float endDistance = Vec3_Dot_0060D8E0(end, &normal) - planeDistance;
    if (!((double)endDistance * startDistance < 0.0)) {
        return 0;
    }

    Vec4 direction = {};
    Vec3_Sub_0060D830(&direction, end, start);
    float approach = Vec3_Dot_0060D8E0(&direction, &normal);
    float fraction = Abs(approach) <= kEpsilon ? 0.0f : -startDistance / approach;

    Vec4 scratch = {};
    Vec3_Scale_0060D860(&scratch, &direction, fraction);
    Vec4 point = {};
    Vec3_Add_0060D800(&point, start, &scratch);

    // Do the inside test in 2D, dropping the axis the normal points along most.
    float sizeX = Abs(normal.x);
    float sizeY = Abs(normal.y);
    float sizeZ = Abs(normal.z);
    float Vec4::*u;
    float Vec4::*v;
    float facing;
    if (sizeY < sizeX && sizeZ < sizeX) {
        u = &Vec4::y;
        v = &Vec4::z;
        facing = normal.x;
    } else if (sizeZ < sizeY) {
        u = &Vec4::z;
        v = &Vec4::x;
        facing = normal.y;
    } else {
        u = &Vec4::x;
        v = &Vec4::y;
        facing = normal.z;
    }
    // Swap two corners when needed, so the winding is always the same.
    const Vec4* second = facing > 0.0f ? v2 : v1;
    const Vec4* third = facing > 0.0f ? v1 : v2;

    Vec2 a = { v0->*u, v0->*v };
    Vec2 b = { second->*u, second->*v };
    Vec2 c = { third->*u, third->*v };
    Vec2 p = { point.*u, point.*v };
    if (EdgeSide(a, b, p) < 0.0 || EdgeSide(a, c, p) > 0.0 || EdgeSide(b, c, p) < 0.0) {
        return 0;
    }

    *outPoint = point;
    *outNormal = *Vec3Negate_0043E9D0(&scratch, &normal);
    *outFraction = fraction;
    return 1;
}

// The nearest point is a corner: gives its distance from the centre.
static float UseCorner(const Vec4* corner, const Vec4* centre, Vec4* closest)
{
    Vec4 difference;
    float distance = Vec3_Length_0060DA40(Vec3Sub_00415CA0(&difference, centre, corner));
    *closest = *corner;
    return distance;
}

// The nearest point is on the edge from -> to. `side` is the edge's 2D cross product with the centre
// (so side / length is the distance within the plane) and `along` the dot product.
static float UseEdge(const Vec4* from, const Vec4* to, const Vec4* centre, float planeDistance,
                     float lengthSquared, double along, double side, Vec4* closest)
{
    float t = (float)(along / lengthSquared);
    if (t <= 0.0f) {
        return UseCorner(from, centre, closest);
    }
    if (t >= 1.0f) {
        return UseCorner(to, centre, closest);
    }
    float length = (float)sqrt(lengthSquared);
    float inPlane = (float)(side / length);
    float distanceSquared = (float)((double)inPlane * inPlane + (double)planeDistance * planeDistance);
    float distance = (float)sqrt(distanceSquared);

    Vec4 edge;
    Vec4 step;
    Vec4 sum;
    *closest = *VectorAdd_004308D0(&sum, from, VectorScale_00430900(&step, Vec3Sub_00415CA0(&edge, to, from), t));
    return distance;
}

// Whether a sphere touches a triangle. Gives the triangle's nearest point to the centre, its normal
// ((v1 - v0) x (v2 - v0)), and how deep the sphere is in.
// @fn 0x0060E0E0 eax(esi,ebx,edi,s0,s1,s2,s3)
extern "C" int32_t Sphere_IntersectTriangle_0060E0E0(const Vec4* v0, const Vec4* v1, const Vec4* v2, const ColSphere_t* sphere,
                                                     Vec4* outPoint, Vec4* outNormal, float* outDepth)
{
    const Vec4* centre = &AT(Vec4, sphere, 0x0);
    float radius = sphere->radius;

    Vec4 toV1 = {};
    Vec3_Sub_0060D830(&toV1, v1, v0);
    Vec4 toV2 = {};
    Vec3_Sub_0060D830(&toV2, v2, v0);
    Vec4 normal = {};
    Vec3_Cross_0060D910(&normal, &toV2, &toV1);
    NormaliseUnlessZero(&normal);

    float centreDot = Vec3_Dot_0060D8E0(centre, &normal);
    float planeDistance = centreDot - Vec3_Dot_0060D8E0(&normal, v0);
    float height = Abs(planeDistance);
    if (radius < height) {
        return 0;
    }

    // Work in the triangle's plane: v0 is the origin, v1 is at (length, 0), v2 at (x2, y2).
    Vec4 axisX = {};
    Vec3_Sub_0060D830(&axisX, v1, v0);
    float length = Vec3_Length_0060DA40(&axisX);
    Vec3_Scale_0060D860(&axisX, &axisX, length == 0.0f ? 0.0f : (float)(1.0 / length));
    Vec4 axisY = {};
    Vec3_Cross_0060D910(&axisY, &axisX, &normal);

    Vec4 offset = {};
    Vec3_Sub_0060D830(&offset, v2, v0);
    float x2 = Vec3_Dot_0060D8E0(&axisX, &offset);
    float y2 = Vec3_Dot_0060D8E0(&axisY, &offset);
    offset = {};
    Vec3_Sub_0060D830(&offset, centre, v0);
    float x = Vec3_Dot_0060D8E0(&axisX, &offset);
    float y = Vec3_Dot_0060D8E0(&axisY, &offset);

    // Which of the three edges the centre is on the inner side of.
    double side01 = (double)length * y - (double)x * 0.0;
    double edge12X = (double)x2 - length;
    double fromV1X = (double)x - length;
    double side12 = edge12X * y - fromV1X * y2;
    bool inside01 = side01 >= 0.0;
    bool inside02 = (double)x * y2 - (double)x2 * y >= 0.0;
    bool inside12 = side12 >= 0.0;

    Vec4 closest;
    float distance;
    switch (inside01 + inside02 + inside12) {
    case 3: {
        distance = height;
        Vec4 toPlane = {};
        Vec3_Scale_0060D860(&toPlane, &normal, planeDistance);
        Vec4 onPlane = {};
        Vec3_Sub_0060D830(&onPlane, centre, &toPlane);
        closest = onPlane;
        break;
    }
    case 2:
        if (!inside01) {
            float lengthSquared = (float)((double)length * length + 0.0);
            double along = (double)x * length + (double)y * 0.0;
            distance = UseEdge(v0, v1, centre, planeDistance, lengthSquared, along, side01, &closest);
        } else if (!inside02) {
            float lengthSquared = (float)((double)x2 * x2 + (double)y2 * y2);
            double along = (double)y * y2 + (double)x * x2;
            double side02 = (double)x2 * y - (double)x * y2;
            distance = UseEdge(v0, v2, centre, planeDistance, lengthSquared, along, side02, &closest);
        } else {
            float edgeX = (float)edge12X;
            float lengthSquared = (float)((double)edgeX * edgeX + (double)y2 * y2);
            double along = fromV1X * edgeX + (double)y2 * y;
            double side = (double)edgeX * y - fromV1X * y2;
            distance = UseEdge(v1, v2, centre, planeDistance, lengthSquared, along, side, &closest);
        }
        break;
    case 1:
        // Outside two edges: nearest to the corner they share.
        if (inside01) {
            distance = UseCorner(v2, centre, &closest);
        } else if (inside02) {
            distance = UseCorner(v1, centre, &closest);
        } else {
            distance = UseCorner(v0, centre, &closest);
        }
        break;
    default:
        // Only a broken triangle (or NaN) gets here. The original never sets the point: it gives out
        // what is left on its stack, the offset with a double written over x and y.
        distance = 0.0f;
        closest = offset;
        memcpy(&closest, &fromV1X, sizeof(fromV1X));
        break;
    }

    if (!(radius > distance)) {
        return 0;
    }
    Vec4 reversed = {};
    Vec3_Negate_0060D8C0(&reversed, &normal);
    *outNormal = reversed;
    *outPoint = closest;
    *outDepth = radius - distance;
    return 1;
}
