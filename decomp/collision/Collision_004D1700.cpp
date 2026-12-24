// Collision shapes: the bounding box of a set of shapes, a sphere against a triangle, and a line
// against an axis-aligned box.
//
// Points and vectors of the collision code take 16 bytes; the fourth float is 0 unless noted.
#include "mh2/types.h"
#include "mh2/math.h"
#include "mh2/crt.h"
#include "mh2/classes/CColData.h"
#include "mh2/classes/ColArchetype_t.h"
#include "mh2/classes/ColBox_t.h"
#include "mh2/classes/ColLineList_t.h"
#include "mh2/classes/ColLine_t.h"
#include "mh2/classes/ColMesh_t.h"
#include "mh2/classes/ColResult_t.h"
#include "mh2/classes/ColSphereList_t.h"
#include "mh2/classes/ColSphere_t.h"
#include "mh2/classes/ColTriangle_t.h"

static const float MAX_FLOAT = 3.4028234663852886e+38f;

// ColResult_t::queryShapeType and hitShapeType
enum { SHAPE_BOX = 3, SHAPE_LINE = 6 };

extern "C" {
extern const Vec4 g_AxisX_006B3218;
extern const Vec4 g_AxisY_006B3228;
extern const Vec4 g_AxisZ_006B3238;

// @abi 0x004DB640 eax(ecx,s0)
ColSphere_t* ColSphereList_t_GetSphere_004DB640(ColSphereList_t* self, uint32_t index);
// @abi 0x004DB020 eax(ecx,s0)
ColLine_t* ColLineList_t_GetLine_004DB020(ColLineList_t* self, uint32_t index);

// @abi 0x00580410 void(ecx,s0,s1)
void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060D910 void(s0,s1,s2)
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
// @abi 0x0060DA30 st0(s0)
float Vec3_LengthSquared_0060DA30(const void* v);

// These four return out.
// @abi 0x00430900 eax(s0,s1,s2)
Vec4* VectorScale_00430900(Vec4* out, const void* v, float scale);
// @abi 0x00415CA0 eax(s0,s1,s2)
Vec4* Vec3Sub_00415CA0(Vec4* out, const void* a, const void* b);
// @abi 0x004308D0 eax(s0,s1,s2)
Vec4* VectorAdd_004308D0(Vec4* out, const void* a, const void* b);
// @abi 0x0043E9D0 eax(s0,s1)
Vec4* Vec3Negate_0043E9D0(Vec4* out, const void* v);

// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const void* self);
// @abi 0x0041A840 void(ecx)
void Vec3Normalise_0041A840(void* self);
// Copies all four floats.
// @abi 0x00414BF0 eax(ecx,s0)
void* Vec4_t_Set_00414BF0(void* self, const void* v);
}

// The box around everything added to it. Values stay unrounded until they are stored.
struct Bounds {
    Vec3 min;
    Vec3 max;

    void AddMin(double x, double y, double z)
    {
        if (min.x > x) min.x = (float)x;
        if (min.y > y) min.y = (float)y;
        if (min.z > z) min.z = (float)z;
    }
    void AddMax(double x, double y, double z)
    {
        if (max.x < x) max.x = (float)x;
        if (max.y < y) max.y = (float)y;
        if (max.z < z) max.z = (float)z;
    }
    void Add(const Vec3& p)
    {
        AddMin(p.x, p.y, p.z);
        AddMax(p.x, p.y, p.z);
    }
};

static void StoreBox(ColBox_t* box, const Vec3& min, const Vec3& max)
{
    box->min = min;
    AT(float, box, 0x0C) = 0.0f;
    box->max = max;
    AT(float, box, 0x1C) = 0.0f;
}

// Fits the local box around the mesh vertices, spheres and lines (cylinders are left out), then
// sets the world box to the one around the local box's eight transformed corners. Returns 0 if
// the shapes have no box.
// @fn 0x004D1700 eax(ecx)
extern "C" int32_t CColData_ComputeLocalBox_004D1700(CColData* self)
{
    if (!self->archetype->box) {
        return 0;
    }

    Bounds local = {{MAX_FLOAT, MAX_FLOAT, MAX_FLOAT}, {-MAX_FLOAT, -MAX_FLOAT, -MAX_FLOAT}};

    const ColMesh_t* mesh = self->archetype->mesh;
    if (mesh) {
        const Vec4* vertices = (const Vec4*)mesh->vertices;
        for (uint32_t i = 0; i < mesh->vertexCount; i++) {
            const Vec3 vertex = {vertices[i].x, vertices[i].y, vertices[i].z};
            local.Add(vertex);
        }
    }

    if (self->archetype->spheres) {
        for (uint32_t i = 0; i < self->archetype->spheres->count; i++) {
            const Vec3 centre = ColSphereList_t_GetSphere_004DB640(self->archetype->spheres, i)->centre;
            const double radius = ColSphereList_t_GetSphere_004DB640(self->archetype->spheres, i)->radius;
            local.AddMin(centre.x - radius, centre.y - radius, centre.z - radius);
            local.AddMax(centre.x + radius, centre.y + radius, centre.z + radius);
        }
    }

    if (self->archetype->lines) {
        for (uint32_t i = 0; i < self->archetype->lines->count; i++) {
            local.Add(ColLineList_t_GetLine_004DB020(self->archetype->lines, i)->Start);
            local.Add(ColLineList_t_GetLine_004DB020(self->archetype->lines, i)->End);
        }
    }

    ColBox_t* box = self->archetype->box;
    StoreBox(box, local.min, local.max);

    const Vec3 lo = box->min;
    const Vec3 hi = box->max;
    Vec4 corners[8] = {
        {lo.x, lo.y, lo.z, 0.0f},
        {lo.x, lo.y, hi.z, 0.0f},
        {hi.x, lo.y, lo.z, 0.0f},
        {hi.x, lo.y, hi.z, 0.0f},
        {lo.x, hi.y, lo.z, 0.0f},
        {lo.x, hi.y, hi.z, 0.0f},
        {hi.x, hi.y, lo.z, 0.0f},
        {hi.x, hi.y, hi.z, 0.0f},
    };
    for (Vec4& corner : corners) {
        Vec3_TransformBy_00580410(&corner, &corner, self->matrix);
    }

    Vec3 worldMin = {MAX_FLOAT, MAX_FLOAT, MAX_FLOAT};
    Vec3 worldMax = {-MAX_FLOAT, -MAX_FLOAT, -MAX_FLOAT};
    for (const Vec4& corner : corners) {
        worldMin.x = corner.x > worldMin.x ? worldMin.x : corner.x;
        worldMax.x = corner.x < worldMax.x ? worldMax.x : corner.x;
        worldMin.y = corner.y > worldMin.y ? worldMin.y : corner.y;
        worldMax.y = corner.y < worldMax.y ? worldMax.y : corner.y;
        worldMin.z = corner.z > worldMin.z ? worldMin.z : corner.z;
        worldMax.z = corner.z < worldMax.z ? worldMax.z : corner.z;
    }
    StoreBox(self->instance->box, worldMin, worldMax);
    return 1;
}

// The point of the edge from -> to at fraction t, kept between its ends.
static Vec4 PointOnEdge(const Vec3* from, const Vec3* to, float t)
{
    if (t <= 0.0f) {
        return *(const Vec4*)from;
    }
    if (1.0f <= t) {
        return *(const Vec4*)to;
    }
    Vec4 edge, offset, point;
    return *VectorAdd_004308D0(&point, from,
                               VectorScale_00430900(&offset, Vec3Sub_00415CA0(&edge, to, from), t));
}

// Tests a sphere against a triangle: finds the triangle's point closest to the centre (on its
// face, an edge or a corner) and reports a hit if it lies within the radius, the centre is not
// behind the triangle, and it is nearer than *distance, which is squared and gets lowered.
// The result's point is the sphere's surface point towards the triangle.
// @fn 0x0041F086 eax(s0,s1,s2,s3)
extern "C" int32_t Sphere_HitTriangle_0041F086(ColSphere_t* sphere, ColTriangle_t* triangle, ColResult_t* result,
                                              float* distance)
{
    const Vec3* normal = &triangle->normal;
    float planeDistance = Vec3_Dot_0060D8E0(normal, &sphere->centre);
    planeDistance = planeDistance - triangle->planeD;
    if (sphere->radius < fabs(planeDistance)) {
        return 0;
    }

    const Vec3* v0 = triangle->v0;
    const Vec3* v1 = triangle->v1;
    const Vec3* v2 = triangle->v2;

    // Work in the triangle's plane: v0 is the origin, x runs along v0 -> v1.
    Vec4 xAxis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&xAxis, v1, v0);
    const float lengthSq = (float)((double)xAxis.y * xAxis.y + (double)xAxis.x * xAxis.x + (double)xAxis.z * xAxis.z);
    const float length = (float)sqrt((double)lengthSq);
    if (length == 0.0f) {
        return 0;
    }
    const float scale = (float)(1.0 / length);
    xAxis.x *= scale;
    xAxis.y *= scale;
    xAxis.z *= scale;
    Vec4 yAxis = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Cross_0060D910(&yAxis, &xAxis, normal);

    Vec4 fromV0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromV0, v2, v0);
    const float v2X = Vec3_Dot_0060D8E0(&xAxis, &fromV0);
    const float v2Y = Vec3_Dot_0060D8E0(&yAxis, &fromV0);

    Vec4 centreFromV0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&centreFromV0, &sphere->centre, v0);
    const float centreX = Vec3_Dot_0060D8E0(&xAxis, &centreFromV0);
    const float centreY = Vec3_Dot_0060D8E0(&yAxis, &centreFromV0);

    // Which edges is the centre on the inner side of? v1 is at (length, 0).
    const double v1Y = 0.0;
    const double edge12X = (double)v2X - length;
    const double edge12Y = (double)v2Y - v1Y;
    const double fromV1X = (double)centreX - length;
    const double fromV1Y = (double)centreY - v1Y;
    const bool inside01 = (double)length * centreY - v1Y * centreX >= 0.0;
    const bool inside20 = (double)centreX * v2Y - (double)centreY * v2X >= 0.0;
    const bool inside12 = edge12X * fromV1Y - fromV1X * edge12Y >= 0.0;

    Vec4 closest = {0.0f, 0.0f, 0.0f, 0.0f};
    switch (inside01 + inside20 + inside12) {
    case 3: {  // over the face
        Vec4 scaled;
        const Vec4 toPlane = *VectorScale_00430900(&scaled, normal, planeDistance);
        Vec3_Sub_0060D830(&closest, &sphere->centre, &toPlane);
        break;
    }
    case 2:  // beyond one edge
        if (!inside01) {
            const float edgeSq = (float)((double)length * length + v1Y * v1Y);
            const float t = (float)(((double)centreX * length + centreY * v1Y) / edgeSq);
            closest = PointOnEdge(v0, v1, t);
        } else if (!inside20) {
            const float edgeSq = (float)((double)v2Y * v2Y + (double)v2X * v2X);
            const float t = (float)(((double)centreY * v2Y + (double)centreX * v2X) / edgeSq);
            closest = PointOnEdge(v0, v2, t);
        } else {
            const float edgeX = (float)edge12X;
            const float edgeY = (float)edge12Y;
            const float edgeSq = (float)((double)edgeY * edgeY + (double)edgeX * edgeX);
            const float t = (float)((edgeX * fromV1X + edgeY * fromV1Y) / edgeSq);
            closest = PointOnEdge(v1, v2, t);
        }
        break;
    case 1:  // beyond two edges: the corner they share
        if (inside01) {
            closest = *(const Vec4*)v2;
        } else if (inside20) {
            closest = *(const Vec4*)v1;
        } else {
            closest = *(const Vec4*)v0;
        }
        break;
    default:
        return 0;
    }

    const float radius = sphere->radius;
    const float radiusSq = (float)((double)radius * radius);
    Vec4 direction = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&direction, &closest, &sphere->centre);
    const float distanceSq = Vec3_LengthSquared_0060DA30(&direction);
    if (radiusSq < distanceSq) {
        return 0;
    }
    if (0.0f < Vec3_Dot_0060D8E0(&direction, normal)) {
        return 0;  // the centre is behind the triangle
    }
    if (!(*distance > distanceSq)) {
        return 0;
    }
    *distance = distanceSq;

    if (distanceSq == 0.0f) {
        // The centre is on the triangle. This also copies planeD into the fourth float.
        Vec4_t_Set_00414BF0(&result->normal, normal);
    } else {
        if (!Vec3IsZero_0041A300(&direction)) {
            Vec3Normalise_0041A840(&direction);
        }
        Vec4 negated;
        Vec4_t_Set_00414BF0(&result->normal, Vec3Negate_0043E9D0(&negated, &direction));
    }

    Vec4 toSurface, point;
    Vec4_t_Set_00414BF0(&result->point,
                        VectorAdd_004308D0(&point, &sphere->centre,
                                           VectorScale_00430900(&toSurface, &direction, radius)));
    return 1;
}

// Finds where a line enters a box from outside. *fraction is the part of the line to look at
// (at most 1); a hit nearer than that lowers it. The result's distance is squared.
// @fn 0x004D7E60 eax(s0,s1,s2,s3)
extern "C" int32_t Line_HitBox_004D7E60(ColLine_t* line, ColBox_t* box, ColResult_t* result, float* fraction)
{
    static const int OTHER_AXES[3][2] = {{1, 2}, {0, 2}, {0, 1}};
    const Vec4* const axes[3] = {&g_AxisX_006B3218, &g_AxisY_006B3228, &g_AxisZ_006B3238};

    float point[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec4 normal = {0.0f, 0.0f, 0.0f, 0.0f};
    float nearest = 1.0f;
    if (1.0f < *fraction) {
        *fraction = 1.0f;
    }

    const float* start = &line->Start.x;
    const float* end = &line->End.x;
    const float* min = &box->min.x;
    const float* max = &box->max.x;

    // The six faces: min and max of x, then y, then z.
    for (int face = 0; face < 6; face++) {
        const int axis = face / 2;
        const bool isMaxFace = (face & 1) != 0;
        const int u = OTHER_AXES[axis][0];
        const int v = OTHER_AXES[axis][1];

        // How far outside the face the two ends are; only a line going inwards can enter.
        const float plane = isMaxFace ? max[axis] : min[axis];
        const float startOutside = isMaxFace ? start[axis] - plane : plane - start[axis];
        const float endOutside = isMaxFace ? end[axis] - plane : plane - end[axis];
        if (!(startOutside > 0.0f) || !(endOutside < 0.0f)) {
            continue;
        }

        const float t = (float)(startOutside / ((double)startOutside - endOutside));
        const float hitU = (float)(((double)end[u] - start[u]) * t + start[u]);
        const float hitV = (float)(((double)end[v] - start[v]) * t + start[v]);
        if (min[u] < hitU && max[u] > hitU && min[v] < hitV && max[v] > hitV && nearest > t) {
            point[axis] = plane;
            point[u] = hitU;
            point[v] = hitV;
            if (isMaxFace) {
                normal = *axes[axis];
            } else {
                normal = {axis == 0 ? -1.0f : 0.0f, axis == 1 ? -1.0f : 0.0f, axis == 2 ? -1.0f : 0.0f, 0.0f};
            }
            nearest = t;
        }
    }

    if (!(*fraction > nearest)) {
        return 0;
    }

    result->point = {point[0], point[1], point[2]};
    AT(float, result, 0x0C) = 0.0f;
    AT(Vec4, &result->normal, 0) = normal;
    result->queryShape = line;
    result->queryShapeType = SHAPE_LINE;
    result->hitShape = box;
    result->hitShapeType = SHAPE_BOX;

    Vec4 fromStart = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&fromStart, point, &line->Start);
    result->distance = Vec3_LengthSquared_0060DA30(&fromStart);
    *fraction = nearest;
    return 1;
}
