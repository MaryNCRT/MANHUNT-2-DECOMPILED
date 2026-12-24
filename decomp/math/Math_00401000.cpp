// Random numbers, small vector helpers, angles and other scalar maths.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/GraphNode_t.h"
#include "mh2/classes/SearchSphere_t.h"

extern "C" {
double log10(double x);

void Vec3_Sub_0060D830(void* out, const void* a, const void* b);
void Vec3_Scale_0060D860(void* out, const void* v, float scale);
void Vec3_Cross_0060D910(void* out, const void* a, const void* b);
float Vec3_LengthSquared_0060DA30(const void* v);
float Vec3_Length_0060DA40(const void* v);
word_t Mem_Alloc_00580ED0(word_t size);
void Matrix_SetIdentity_0057E390(void* self);
int32_t GraphNode_t_IsDirectionBlocked_0041A900(GraphNode_t* self, const Vec3* direction);

extern int32_t g_RandomSeed_006DDB90;
}
// @abi 0x0060D830 void(s0,s1,s2)
// @abi 0x0060D860 void(s0,s1,s2)
// @abi 0x0060D910 void(s0,s1,s2)
// @abi 0x0060DA30 st0(s0)
// @abi 0x0060DA40 st0(s0)
// @abi 0x00580ED0 eax(s0)
// @abi 0x0057E390 void(ecx)
// @abi 0x0041A900 eax(ecx,s0)

// Park-Miller "minimal standard" generator: seed = seed * 16807 mod (2^31 - 1).
static inline int32_t StepRandomSeed()
{
    int32_t seed = g_RandomSeed_006DDB90;
    // Unsigned so that the products may wrap, as they do in the original.
    seed = (int32_t)((uint32_t)seed * 16807u - (uint32_t)(seed / 127773) * 0x7FFFFFFFu);
    g_RandomSeed_006DDB90 = seed;
    if (seed <= 0) {
        seed = (int32_t)((uint32_t)seed + 0x7FFFFFFFu);
        g_RandomSeed_006DDB90 = seed;
    }
    return seed;
}

// Next random integer, 1 .. 2^31 - 2.
// @fn 0x00401000 eax()
extern "C" int32_t Random_00401000()
{
    return StepRandomSeed();
}

// Next random number scaled to 0..1 (rounding to float can give exactly 1).
// @fn 0x00401040 st0()
extern "C" float RandomFloat_00401040()
{
    uint32_t value = (uint32_t)StepRandomSeed();
    return (float)((double)value * 4.656612873077393e-10);  // 1 / 2^31
}

// out = a x b
// @fn 0x00401AA0 void(ecx,s0,s1)
extern "C" void VecCross_00401AA0(Vec3* out, const Vec3* a, const Vec3* b)
{
    Vec3_Cross_0060D910(out, a, b);
}

// out = v / divisor (no check for zero)
// @fn 0x00414C10 void(ecx,s0,s1)
extern "C" void Vec3Divide_00414C10(Vec3* out, const Vec3* v, float divisor)
{
    Vec3_Scale_0060D860(out, v, (float)(1.0 / divisor));
}

// Squared distance between two points.
// @fn 0x00415C60 st0(ecx,s0)
extern "C" float Vec3DistanceSquared_00415C60(const Vec3* self, const Vec3* other)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, self, other);
    return Vec3_LengthSquared_0060DA30(&delta);
}

// @fn 0x0041A2C0 st0(s0)
extern "C" float FloorF_0041A2C0(float x)
{
    return (float)floor(x);
}

// @fn 0x0041A2E0 eax(s0)
extern "C" int32_t FloorToInt_0041A2E0(float x)
{
    return (int32_t)(float)floor(x);
}

// True when every axis is within 0.00001 of zero.
// @fn 0x0041A300 eax(ecx)
extern "C" int32_t Vec3IsZero_0041A300(const Vec3* self)
{
    const float epsilon = 1e-05f;
    return (float)fabs(self->x) <= epsilon && (float)fabs(self->y) <= epsilon && (float)fabs(self->z) <= epsilon;
}

// out = v * scale
// @fn 0x0041A350 void(ecx,s0,s1)
extern "C" void Vec3ScaleTo_0041A350(Vec3* out, const Vec3* v, float scale)
{
    Vec3_Scale_0060D860(out, v, scale);
}

// Makes the vector unit length; a zero vector is left alone.
// @fn 0x0041A840 void(ecx)
extern "C" void Vec3Normalise_0041A840(Vec3* self)
{
    if (!Vec3IsZero_0041A300(self)) {
        Vec3_Scale_0060D860(self, self, (float)(1.0 / Vec3_Length_0060DA40(self)));
    }
}

// @fn 0x0041AFE0 st0(ecx,s0)
extern "C" float Vec3Distance_0041AFE0(const Vec3* self, const Vec3* other)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, self, other);
    return Vec3_Length_0060DA40(&delta);
}

// True when a and b are no further apart than the radius whose square is given.
// @fn 0x0042D880 eax(s0,s1,s2)
extern "C" int32_t IsWithinRadiusSq_0042D880(const Vec3* a, const Vec3* b, float radiusSq)
{
    Vec4 delta = {0.0f, 0.0f, 0.0f, 0.0f};
    Vec3_Sub_0060D830(&delta, a, b);
    if (radiusSq < Vec3_LengthSquared_0060DA30(&delta)) {
        return 0;
    }
    return 1;
}

// True when the graph node we stand on (+0x2C) has no blocked connection in this direction.
// The one caller passes CNavigation + 4, which makes the field CNavigation::m_pCurrentNode.
// @fn 0x0042EB20 eax(ecx,s0)
extern "C" int32_t IsDirectionClear_0042EB20(void* self, const Vec3* direction)
{
    return GraphNode_t_IsDirectionBlocked_0041A900(AT(GraphNode_t*, self, 0x2C), direction) == 0;
}

// Divides in place; dividing by zero gives a zero vector.
// @fn 0x0043DB80 eax(ecx,s0)
extern "C" Vec3* Vec3DivideScalar_0043DB80(Vec3* self, float divisor)
{
    float scale = divisor == 0.0f ? 0.0f : (float)(1.0 / divisor);
    Vec3_Scale_0060D860(self, self, scale);
    return self;
}

// @fn 0x0043EA00 eax(ecx,s0,s1)
extern "C" SearchSphere_t* SearchSphere_t_Constructor_0043EA00(SearchSphere_t* self, const Vec4* centre, float radius)
{
    AT(float, self, 0x24) = 0.0f;
    self->centreCopy.z = 0.0f;
    self->centreCopy.y = 0.0f;
    self->centreCopy.x = 0.0f;
    self->radius = radius;
    self->radiusSq = radius * radius;
    // Both centres are copied with their fourth word (w).
    self->centre.x = centre->x;
    self->centre.y = centre->y;
    self->centre.z = centre->z;
    AT(float, self, 0xC) = centre->w;
    self->centreCopy.x = self->centre.x;
    self->centreCopy.y = self->centre.y;
    self->centreCopy.z = self->centre.z;
    AT(float, self, 0x24) = AT(float, self, 0xC);
    return self;
}

// out = self x other
// @fn 0x0044FB10 eax(ecx,s0,s1)
extern "C" Vec4* CrossProduct_0044FB10(const Vec3* self, Vec4* out, const Vec3* other)
{
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
    Vec3_Cross_0060D910(out, self, other);
    return out;
}

// atan2 in radians that gives 0 for (0, 0).
// @fn 0x004890D0 st0(s0,s1)
extern "C" float Atan2Safe_004890D0(float y, float x)
{
    if (y == 0.0f && x == 0.0f) {
        return 0.0f;
    }
    return (float)atan2(y, x);
}

// -1 for negative numbers, otherwise 1 (zero too).
// @fn 0x00489120 st0(s0)
extern "C" float Sign_00489120(float x)
{
    return x < 0.0f ? -1.0f : 1.0f;
}

// @fn 0x00489170 st0(ecx)
extern "C" float Vec2Length_00489170(const Vec2* self)
{
    float lengthSq = (float)((double)self->x * self->x + (double)self->y * self->y);
    return (float)sqrt(lengthSq);
}

// Divides in place (no check for zero).
// @fn 0x004891A0 eax(ecx,s0)
extern "C" Vec2* Vec2DivideBy_004891A0(Vec2* self, float divisor)
{
    float scale = (float)(1.0 / divisor);
    self->x = self->x * scale;
    self->y = self->y * scale;
    return self;
}

// Random integer from 0 to limit - 1.
// @fn 0x00489320 eax(s0)
extern "C" int32_t RandomInt_00489320(int32_t limit)
{
    return (int32_t)(((int64_t)(uint32_t)Random_00401000() * limit) >> 31);
}

// Makes the vector unit length (no check for a zero vector).
// @fn 0x0048BE70 void(ecx)
extern "C" void Vec2Normalise_0048BE70(Vec2* self)
{
    float lengthSq = (float)((double)self->x * self->x + (double)self->y * self->y);
    float length = (float)sqrt(lengthSq);
    self->x = self->x / length;
    self->y = self->y / length;
}

// Sets the rotation by an angle in degrees around a unit axis.
// @fn 0x00494080 void(ecx,s0,s1)
extern "C" void Quat_t_SetAxisAngle_00494080(Quat* self, const Vec3* axis, float degrees)
{
    float radians = (float)(degrees * 3.1415927410125732 / 180.0);
    float halfAngle = (float)(radians * 0.5);
    float sine = (float)sin(halfAngle);
    self->x = axis->x * sine;
    self->y = axis->y * sine;
    self->z = axis->z * sine;
    self->w = (float)cos(halfAngle);
}

// Brings an angle in degrees into -180..180, in place.
// @fn 0x00494100 void(s0)
extern "C" void WrapAngle180_00494100(float* angle)
{
    while (*angle < -180.0f) {
        *angle = (float)(*angle + 360.0);
    }
    while (*angle > 180.0f) {
        *angle = (float)(*angle - 360.0);
    }
}

// Arc sine in radians: atan2(x, sqrt(1 - x^2)).
// @fn 0x0049AA50 st0(s0)
extern "C" float ArcSin_0049AA50(float x)
{
    float cosineSq = (float)(1.0 - (double)x * x);
    float cosine = (float)sqrt(cosineSq);
    return (float)atan2(x, cosine);
}

// Allocates a 4x4 matrix, all zero except the last element, and makes it the identity if asked.
// Like the original it does not check for a failed allocation before SetIdentity.
// @fn 0x004A1C80 eax(s0:b)
extern "C" Matrix* Matrix_t_CreateMatrixArrayItem_004A1C80(bool identity)
{
    Matrix* matrix = (Matrix*)Mem_Alloc_00580ED0(0x40);
    if (matrix) {
        for (int row = 0; row < 4; row++) {
            for (int column = 0; column < 4; column++) {
                matrix->m[row][column] = 0.0f;
            }
        }
        matrix->m[3][3] = 1.0f;
    }
    if (identity) {
        Matrix_SetIdentity_0057E390(matrix);
    }
    return matrix;
}

// How far value is above low, capped at high, divided by range; 0 at or below low.
// @fn 0x004B5400 st0(s0,s1,s2,s3)
extern "C" float RemapClamped_004B5400(float value, float low, float high, float range)
{
    if (low < value) {
        if (high < value) {
            return (float)(((double)high - low) / range);
        }
        return (float)(((double)value - low) / range);
    }
    return 0.0f;
}

// Logarithm to base 2.
// @fn 0x004BDE90 st0(s0)
extern "C" float Log2_004BDE90(float x)
{
    if (x == 1.0f) {
        return 0.0f;
    }
    return (float)((float)log10(x) / 0.3010300099849701);  // log10(2)
}
