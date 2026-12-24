// Scalar easing, random ranges, headings and angles, and the matrix/quaternion conversions.
// Matrices act on row vectors: out = v * M, translation in the last row.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/QuatSlerpState.h"

// How far a value may go and how much it may change per step.
struct ApproachLimits {
    float min;
    float max;
    float rate;
};
MH2_SIZE(ApproachLimits, 12);

extern "C" {
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x004890D0 st0(s0,s1)
float Atan2Safe_004890D0(float y, float x);
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057E810 st0(s0,s1,s2,s3,s4,s5,s6,s7,s8)
float Determinant3x3_0057E810(float a, float b, float c, float d, float e, float f, float g, float h, float i);
// @abi 0x0057E9F0 void(ecx,s0)
void Matrix_SetInverseOf_0057E9F0(Matrix* self, const Matrix* source);
// @abi 0x0060D800 void(s0,s1,s2)
void Vec3_Add_0060D800(void* out, const void* a, const void* b);
// @abi 0x0060D830 void(s0,s1,s2)
void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
// @abi 0x0060D8C0 void(s0,s1)
void Vec3_Negate_0060D8C0(void* out, const void* v);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const void* a, const void* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const void* v);

extern float g_FrameTime_006ECE68;
}

// The original's float versions of these angles, used as doubles.
static const double kHalfPi = 1.5707963705062866;
static const double kPi = 3.1415927410125732;
static const double kThreeHalfPi = 4.71238899230957;
static const double kTwoPi = 6.2831854820251465;
static const double kRadiansToDegrees = 57.295780181884766;

static inline float Abs(float x)
{
    return (float)fabs(x);
}

// True when every axis is within 0.00001 of zero.
static inline bool IsNearZero(const Vec4& v)
{
    const float epsilon = 1e-05f;
    return Abs(v.x) <= epsilon && Abs(v.y) <= epsilon && Abs(v.z) <= epsilon;
}

static inline void NormaliseUnlessZero(Vec4* v)
{
    if (!IsNearZero(*v)) {
        Vec3_Scale_0060D860(v, v, (float)(1.0 / Vec3_Length_0060DA40(v)));
    }
}

static inline float ClampCosine(float cosine)
{
    if (cosine > 0.0f) {
        return cosine > 1.0f ? 1.0f : cosine;
    }
    return cosine < -1.0f ? -1.0f : cosine;
}

// Random number 0..1, one of 1024 evenly spaced values.
static inline float RandomFraction()
{
    return (float)((Random_00401000() & 0x3FF) / 1023.0);
}

// Moves the value one step towards the target and keeps it within the limits.
// Returns 0 = target reached, 1 = still moving, 2 = stopped by a limit.
// @fn 0x004941D0 eax(s0,s1,s2)
extern "C" int32_t ApproachClamped_004941D0(const ApproachLimits* limits, float* value, float target)
{
    int32_t result = 1;
    if (limits->rate > Abs((float)((double)*value - target))) {
        result = 0;
        *value = target;
    } else if (*value < target) {
        *value = (float)((double)*value + limits->rate);
    } else if (*value > target) {
        *value = (float)((double)*value - limits->rate);
    }

    if (limits->max < *value) {
        *value = limits->max;
        return 2;
    }
    if (limits->min > *value) {
        *value = limits->min;
        return 2;
    }
    return result;
}

// Moves the value towards the target with constant acceleration over this frame, never past it.
// The speed is dropped first when it points away from the target.
// @fn 0x00512F20 void(s0,s1,s2,s3,s4)
extern "C" void AccelerateTowards_00512F20(float* value, float* speed, float target, float acceleration, float tolerance)
{
    float distance = (float)((double)target - *value);
    float dt = g_FrameTime_006ECE68 > 0.0f ? g_FrameTime_006ECE68 : 0.0001f;
    if (distance < 0.0f) {
        acceleration = -acceleration;
    }
    if (tolerance >= Abs(distance)) {
        *value = target;
        *speed = 0.0f;
        return;
    }

    int32_t wantedSign = distance < 0.0f ? -1 : 1;
    int32_t speedSign = *speed < 0.0f ? -1 : 1;
    if (wantedSign != speedSign) {
        *speed = 0.0f;
    }

    float dtSquared = (float)((double)dt * dt);
    float move = (float)(0.5 * acceleration * dtSquared + (double)*speed * dt);
    *speed = (float)((double)acceleration * dt + *speed);

    float distanceLeft = distance < 0.0f ? -distance : distance;
    float moveLength = move < 0.0f ? -move : move;
    if (moveLength > distanceLeft) {
        move = distance;
    }

    // Original bug: this compares the step itself with the target, not the new value.
    if (tolerance >= Abs((float)((double)move - target))) {
        *value = target;
    } else {
        *value = (float)((double)move + *value);
    }
}

// out = the point of the segment a..b nearest to the given point. No check for a == b.
// @fn 0x00575CE0 void(s0,s1,s2,s3)
extern "C" void ClosestPointOnSegment_00575CE0(Vec3* out, const Vec3* a, const Vec3* b, const Vec3* point)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);

    double alongX = (double)b->x - a->x;
    double dot = ((double)b->y - a->y) * ((double)point->y - a->y)
               + ((double)point->x - a->x) * alongX
               + ((double)point->z - a->z) * ((double)b->z - a->z);
    float lengthSquared = (float)((double)delta.x * delta.x + (double)delta.y * delta.y + (double)delta.z * delta.z);

    float t = (float)(dot / lengthSquared);
    if (t < 0.0f) {
        t = 0.0f;
    } else if (t > 1.0f) {
        t = 1.0f;
    }

    out->x = (float)(alongX * t + a->x);
    out->y = (float)(((double)b->y - a->y) * t + a->y);
    out->z = (float)(((double)b->z - a->z) * t + a->z);
}

// Random integer from low to high inclusive: a random number in 1/255 steps, rounded to the nearest.
// Both ends come up about half as often as the numbers between them.
// @fn 0x0057DBB0 eax(s0,s1)
extern "C" int32_t RandomIntInRange_0057DBB0(int32_t low, int32_t high)
{
    uint32_t range = (uint32_t)high - (uint32_t)low;
    if (range == 0) {
        return low;
    }

    uint32_t steps = (uint32_t)Random_00401000() % (range * 255u);
    float offset = (float)((double)steps / 255.0);
    uint32_t result = (uint32_t)(int64_t)offset + (uint32_t)low;

    // Original bug: the sums treat the numbers as unsigned, so with a negative low the fraction is lost
    // in the rounding to float and the result is not the nearest number.
    float exact = (float)((double)(uint32_t)low + offset);
    float fraction = (float)((double)exact - (double)result);
    if (fraction > 0.5f) {
        result++;
    }
    return (int32_t)result;
}

// Angle of the direction (x, y), 0 .. 2 pi, anticlockwise from +x. (0, 0) gives 0.
// @fn 0x0057DCC0 st0(s0,s1)
extern "C" float GetHeading_0057DCC0(float x, float y)
{
    if (x == 0.0f && y == 0.0f) {
        return 0.0f;
    }

    // The larger part is always the divisor, so the ratio stays within -1 .. 1.
    if (Abs(y) > Abs(x)) {
        if (y > 0.0f) {
            if (x > 0.0f) {
                return (float)(kHalfPi - (float)atan((float)((double)x / y)));
            }
            return (float)((float)atan((float)(-(double)x / y)) + kHalfPi);
        }
        if (x > 0.0f) {
            return (float)((float)atan((float)((double)x / -y)) + kThreeHalfPi);
        }
        return (float)(kThreeHalfPi - (float)atan((float)((double)x / y)));
    }

    if (y > 0.0f) {
        if (x > 0.0f) {
            return (float)atan((float)((double)y / x));
        }
        return (float)(kPi - (float)atan((float)((double)y / -x)));
    }
    if (x > 0.0f) {
        return (float)(kTwoPi - (float)atan((float)(-(double)y / x)));
    }
    return (float)((float)atan((float)((double)y / x)) + kPi);
}

// Compass angle of a unit direction in the ground plane, 0..360 degrees from +z towards +x.
// @fn 0x0057DF90 st0(s0)
extern "C" float DirectionToDegrees_0057DF90(const Vec3* direction)
{
    float x = direction->x;
    float z = direction->z;
    if (x < -1.0f) {
        x = -1.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    if (z < -1.0f) {
        z = -1.0f;
    } else if (z > 1.0f) {
        z = 1.0f;
    }

    float degrees = (float)(ACos_004226E0(z) * 180.0 / kPi);

    // Only the sign of this arcsine is used: it tells the left half from the right half.
    float cosine = (float)sqrt((float)(1.0 - (double)x * x));
    float side = (float)atan2(x, cosine);
    side = (float)(side * 180.0 / kPi);
    if (!(side >= 0.0f)) {
        degrees = (float)(360.0 - degrees);
    }
    return degrees;
}

// Sets the 3x3 part from a quaternion of any length; the other elements stay as they were.
// The result is the transpose of what Quat_ToMatrix gives.
// @fn 0x0057E250 void(ecx,s0)
extern "C" void Matrix_SetFromQuat_0057E250(Matrix* self, const Quat* rotation)
{
    const Quat q = *rotation;
    float norm = (float)((double)q.x * q.x + (double)q.y * q.y + (double)q.z * q.z + (double)q.w * q.w);
    float scale = norm > 0.0f ? (float)(2.0 / norm) : 0.0f;

    float xs = q.x * scale;
    float ys = q.y * scale;
    float zs = q.z * scale;
    float wx = xs * q.w;
    float wy = ys * q.w;
    float wz = zs * q.w;
    float xx = q.x * xs;
    float xy = q.x * ys;
    float xz = q.x * zs;
    float yy = ys * q.y;
    float yz = zs * q.y;
    float zz = zs * q.z;

    float (*m)[4] = self->m;
    m[0][0] = (float)(1.0 - yy - zz);
    m[0][1] = (float)((double)xy - wz);
    m[0][2] = (float)((double)xz + wy);
    m[1][0] = (float)((double)xy + wz);
    m[1][1] = (float)(1.0 - xx - zz);
    m[1][2] = (float)((double)yz - wx);
    m[2][0] = (float)((double)xz - wy);
    m[2][1] = (float)((double)yz + wx);
    m[2][2] = (float)(1.0 - xx - yy);
}

// Swaps rows and columns in place.
// @fn 0x0057E730 void(ecx)
extern "C" void Matrix_Transpose_0057E730(Matrix* self)
{
    const Matrix source = *self;
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            self->m[row][column] = source.m[column][row];
        }
    }
}

// Determinant of the whole 4x4 matrix, expanded along the first row.
// @fn 0x0057E880 st0(ecx)
extern "C" float Matrix_Determinant_0057E880(const Matrix* self)
{
    const float (*m)[4] = self->m;
    float result = (float)((double)Determinant3x3_0057E810(m[1][1], m[1][2], m[1][3],
                                                           m[2][1], m[2][2], m[2][3],
                                                           m[3][1], m[3][2], m[3][3]) * m[0][0] + 0.0);
    result = (float)(result - (double)Determinant3x3_0057E810(m[1][0], m[1][2], m[1][3],
                                                              m[2][0], m[2][2], m[2][3],
                                                              m[3][0], m[3][2], m[3][3]) * m[0][1]);
    result = (float)((double)Determinant3x3_0057E810(m[1][0], m[1][1], m[1][3],
                                                     m[2][0], m[2][1], m[2][3],
                                                     m[3][0], m[3][1], m[3][3]) * m[0][2] + result);
    result = (float)(result - (double)Determinant3x3_0057E810(m[1][0], m[1][1], m[1][2],
                                                              m[2][0], m[2][1], m[2][2],
                                                              m[3][0], m[3][1], m[3][2]) * m[0][3]);
    return result;
}

// self = inverse of source. Without the general flag, source must be a pure rotation plus translation,
// whose inverse is just the opposite translation followed by the transposed rotation.
// @fn 0x0057F450 void(ecx,s0,s1:b)
extern "C" void Matrix_Invert_0057F450(Matrix* self, const Matrix* source, bool general)
{
    if (general) {
        Matrix_SetInverseOf_0057E9F0(self, source);
        return;
    }

    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;
    Matrix translation = {};
    Matrix_SetIdentity_0057E390(&rotation);
    Matrix_SetIdentity_0057E390(&translation);

    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            rotation.m[row][column] = source->m[column][row];
        }
        rotation.m[row][3] = 0.0f;
    }

    Vec4 offset = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Negate_0060D8C0(&offset, source->m[3]);
    translation.m[3][0] = offset.x;
    translation.m[3][1] = offset.y;
    translation.m[3][2] = offset.z;
    translation.m[3][3] = 1.0f;

    Matrix_Multiply_00403418(self, &translation, &rotation);
}

// Quaternion from three rotation angles in radians.
// @fn 0x0057F980 void(ecx,s0,s1,s2)
extern "C" void Quat_SetFromEuler_0057F980(Quat* self, float x, float y, float z)
{
    float halfX = (float)(x * 0.5);
    float cosX = (float)cos(halfX);
    float halfY = (float)(y * 0.5);
    float cosY = (float)cos(halfY);
    float halfZ = (float)(z * 0.5);
    float cosZ = (float)cos(halfZ);
    float sinX = (float)sin(halfX);
    float sinY = (float)sin(halfY);
    float sinZ = (float)sin(halfZ);

    float cosYcosZ = cosY * cosZ;
    float sinYsinZ = sinZ * sinY;
    self->w = (float)((double)cosYcosZ * cosX + (double)sinYsinZ * sinX);
    self->x = (float)((double)cosYcosZ * sinX - (double)sinYsinZ * cosX);
    self->y = (float)((double)sinX * cosY * sinZ + (double)sinY * cosX * cosZ);
    self->z = (float)((double)cosX * cosY * sinZ - (double)sinX * sinY * cosZ);
}

// Writes the rotation of a unit quaternion into the 3x3 part of a matrix; the other elements stay as they were.
// @fn 0x0057FAB0 void(ecx,s0)
extern "C" void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out)
{
    const Quat q = *self;
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float xx = q.x * x2;
    float xy = q.x * y2;
    float xz = q.x * z2;
    float yy = q.y * y2;
    float yz = q.y * z2;
    float zz = q.z * z2;
    float wx = q.w * x2;
    float wy = q.w * y2;
    float wz = q.w * z2;

    float (*m)[4] = out->m;
    m[0][0] = (float)(1.0 - ((double)yy + zz));
    m[1][0] = (float)((double)xy - wz);
    m[2][0] = (float)((double)wy + xz);
    m[0][1] = (float)((double)xy + wz);
    m[1][1] = (float)(1.0 - ((double)xx + zz));
    m[2][1] = (float)((double)yz - wx);
    m[0][2] = (float)((double)xz - wy);
    m[1][2] = (float)((double)yz + wx);
    m[2][2] = (float)(1.0 - ((double)xx + yy));
}

// Works out what a slerp between two unit quaternions needs for any t.
// @fn 0x0057FC50 void(s0,s1,s2)
extern "C" void QuatSlerpSetup_0057FC50(const Quat* from, const Quat* to, QuatSlerpState* state)
{
    float dot = (float)((double)from->y * to->y + (double)from->x * to->x
                        + (double)from->z * to->z + (double)from->w * to->w);

    // q and -q are the same rotation: use the one on the near side.
    if (dot < 0.0f) {
        state->negateTarget = true;
        dot = -dot;
    } else {
        state->negateTarget = false;
    }

    if (dot < 1.0f) {
        float sine = (float)sqrt((float)(1.0 - (double)dot * dot));
        state->inverseSin = (float)(1.0 / sine);
        state->angle = Atan2Safe_004890D0(sine, dot);
    } else {
        state->inverseSin = 0.0f;
        state->angle = 0.0f;
    }
}

// Spherical interpolation, t = 0..1, with the values QuatSlerpSetup prepared for the same pair.
// @fn 0x0057FD10 void(ecx,s0,s1,s2,s3)
extern "C" void Quat_SlerpFromSetup_0057FD10(Quat* self, const Quat* from, const Quat* to, const QuatSlerpState* state, float t)
{
    if (state->angle == 0.0f) {
        // Same rotation: nothing to interpolate.
        *self = *to;
        if (state->negateTarget) {
            self->x = -self->x;
            self->y = -self->y;
            self->z = -self->z;
            self->w = -self->w;
        }
        return;
    }

    float fromAngle = (float)((1.0 - t) * state->angle);
    float fromWeight = (float)sin(fromAngle) * state->inverseSin;
    float toAngle = state->angle * t;
    float toWeight = (float)sin(toAngle) * state->inverseSin;
    if (state->negateTarget) {
        toWeight = -toWeight;
    }

    Quat toPart = {to->x * toWeight, to->y * toWeight, to->z * toWeight, to->w * toWeight};
    Quat fromPart = {from->x * fromWeight, from->y * fromWeight, from->z * fromWeight, from->w * fromWeight};
    self->x = fromPart.x + toPart.x;
    self->y = fromPart.y + toPart.y;
    self->z = fromPart.z + toPart.z;
    self->w = fromPart.w + toPart.w;
}

// Squared distance from a point to an axis-aligned box (box[0] = minimum, box[1] = maximum); 0 inside it.
// @fn 0x0057FF30 st0(s0,s1)
extern "C" float SqDistPointToBox_0057FF30(const float* point, const Vec4* box)
{
    const float* min = &box[0].x;
    const float* max = &box[1].x;
    float distanceSquared = 0.0f;
    for (int axis = 0; axis < 3; axis++) {
        if (min[axis] > point[axis]) {
            float outside = min[axis] - point[axis];
            float squared = outside * outside;
            distanceSquared = squared + distanceSquared;
        }
        if (max[axis] < point[axis]) {
            float outside = point[axis] - max[axis];
            float squared = outside * outside;
            distanceSquared = squared + distanceSquared;
        }
    }
    return distanceSquared;
}

// Signed angle in degrees between two directions seen from above (y is ignored).
// Positive when self is turned from target the way +x is turned from +z.
// @fn 0x00580050 st0(ecx,s0:4)
extern "C" float Vec3_HorizontalAngleTo_00580050(const Vec4* self, Vec4 target)
{
    Vec4 direction = {self->x, 0.0f, self->z, self->w};
    target.y = 0.0f;
    NormaliseUnlessZero(&direction);
    NormaliseUnlessZero(&target);

    // The target turned a quarter circle about y.
    Vec4 side = {target.z, target.y, -target.x, 0.0f};

    float cosine = ClampCosine(Vec3_Dot_0060D8E0(&direction, &target));
    float degrees = (float)(ACos_004226E0(cosine) * kRadiansToDegrees);
    if (Vec3_Dot_0060D8E0(&direction, &side) > 0.0f) {
        return degrees;
    }
    return -degrees;
}

// Angle in degrees between two directions, 0..180.
// @fn 0x00580210 st0(ecx,s0:4)
extern "C" float Vec3_AngleTo_00580210(const Vec4* self, Vec4 target)
{
    Vec4 direction = *self;
    NormaliseUnlessZero(&direction);
    NormaliseUnlessZero(&target);

    float cosine = ClampCosine(Vec3_Dot_0060D8E0(&direction, &target));
    return (float)(ACos_004226E0(cosine) * kRadiansToDegrees);
}

// Point at t = 0..1 on the cubic Bezier curve from p0 to p3 with control points p1 and p2.
// @fn 0x005824C0 eax(s0,s1,s2,s3,s4,s5)
extern "C" Vec4* CubicBezier_005824C0(Vec4* out, const Vec3* p0, const Vec3* p1, const Vec3* p2, const Vec3* p3, float t)
{
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;

    float u = (float)(1.0 - t);
    float uSquared = u * u;
    float uCubed = u * uSquared;
    float tSquared = t * t;
    float tCubed = t * tSquared;

    Vec4 term3 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&term3, p3, tCubed);
    Vec4 term2 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&term2, p2, (float)(tSquared * 3.0 * u));
    Vec4 term1 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&term1, p1, (float)(t * 3.0 * uSquared));
    Vec4 term0 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Scale_0060D860(&term0, p0, uCubed);

    Vec4 sum01 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum01, &term0, &term1);
    Vec4 sum012 = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum012, &sum01, &term2);
    Vec4 sum = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Add_0060D800(&sum, &sum012, &term3);
    *out = sum;
    return out;
}

// Random point in the box min..max. The box size is cut to whole units on each axis, so an axis
// less than one unit wide does not vary.
// @fn 0x005EA510 void(s0,s1,s2)
extern "C" void RandomVecInBox_005EA510(const Vec4* min, const Vec4* max, Vec4* out)
{
    int32_t sizeX = (int32_t)((double)max->x - min->x);
    int32_t sizeY = (int32_t)((double)max->y - min->y);
    int32_t sizeZ = (int32_t)((double)max->z - min->z);

    out->x = sizeX != 0 ? (float)((double)RandomFraction() * sizeX + min->x) : min->x;
    out->y = sizeY != 0 ? (float)((double)RandomFraction() * sizeY + min->y) : min->y;
    // Original quirk: a flat z takes the maximum where x and y take the minimum.
    out->z = sizeZ != 0 ? (float)((double)RandomFraction() * sizeZ + min->z) : max->z;
}

// Rotates v by a unit quaternion: q * v * conjugate(q). The result's w is 1.
// @fn 0x005FC610 eax(s0,s1,s2)
extern "C" Vec4* RotateVecByQuat_005FC610(Vec4* out, const Quat* q, const Vec4* v)
{
    // q * v
    float x = (float)((double)q->w * v->x + (double)q->y * v->z - (double)q->z * v->y);
    float y = (float)((double)v->y * q->w - (double)v->z * q->x + (double)q->z * v->x);
    float z = (float)((double)v->z * q->w + (double)v->y * q->x - (double)q->y * v->x);
    float w = (float)(-((double)q->x * v->x) - (double)q->y * v->y - (double)q->z * v->z);

    // times the conjugate
    float cx = -q->x;
    float cy = -q->y;
    float cz = -q->z;
    out->x = (float)((double)cx * w + (double)q->w * x + (double)cz * y - (double)cy * z);
    out->y = (float)((double)cy * w - (double)cz * x + (double)q->w * y + (double)cx * z);
    out->z = (float)((double)cy * x + (double)cz * w - (double)cx * y + (double)q->w * z);
    out->w = 1.0f;
    return out;
}
