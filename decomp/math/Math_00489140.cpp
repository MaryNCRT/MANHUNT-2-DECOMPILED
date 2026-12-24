// Small float, random number, vector, quaternion and matrix helpers.
// Matrices act on row vectors: out = v * M.
#include "mh2/crt.h"
#include "mh2/math.h"
#include "mh2/classes/CIniFileHandler.h"
#include "mh2/classes/FxPlane_t.h"
#include "mh2/classes/neo_Cylinder.h"

// A range that random values are picked from.
struct FloatRange {
    float min, max;
};
MH2_SIZE(FloatRange, 8);

// What QuatSlerpSetup works out once per pair of quaternions.
struct QuatSlerpState {
    float angle;            // between the two; 0 means "too close, just use the target"
    float inverseSin;       // 1 / sin(angle)
    bool negateTarget;      // take the short way round
};
MH2_SIZE(QuatSlerpState, 12);

// Two rotations with their prepared interpolation (CPed keeps one at 0x3E0).
struct QuatBlend {
    Quat from;
    Quat to;
    QuatSlerpState slerp;
};
MH2_OFFSET(QuatBlend, slerp, 0x20);

extern "C" {
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x00401040 st0()
float RandomFloat_00401040();
// @abi 0x00403418 void(ecx,s0,s1)
void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b);
// @abi 0x0041A300 eax(ecx)
int32_t Vec3IsZero_0041A300(const Vec3* self);
// @abi 0x004226E0 st0(s0)
float ACos_004226E0(float x);
// @abi 0x00494080 void(ecx,s0,s1)
void Quat_t_SetAxisAngle_00494080(Quat* self, const Vec3* axis, float degrees);
// @abi 0x0053B4C0 eax(ecx,s0,s1)
int32_t CIniFileHandler_ReadFloat2_0053B4C0(CIniFileHandler* self, float* a, float* b);
// @abi 0x0057E390 void(ecx)
void Matrix_SetIdentity_0057E390(void* self);
// @abi 0x0057FAB0 void(ecx,s0)
void Quat_ToMatrix_0057FAB0(const Quat* self, Matrix* out);
// @abi 0x0057FD10 void(ecx,s0,s1,s2,s3)
void Quat_SlerpFromSetup_0057FD10(Quat* self, const Quat* from, const Quat* to, const QuatSlerpState* state, float t);
// @abi 0x00580390 void(ecx,s0,s1)
void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix);
// @abi 0x00580EF0 void(s0)
void Mem_Free_00580EF0(void* memory);
// @abi 0x00584320 void(ecx)
void Sub_00584320(neo_Cylinder* self);
// @abi 0x0060D860 void(s0,s1,s2)
void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale);
// @abi 0x0060D8E0 st0(s0,s1)
float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b);
// @abi 0x0060DA40 st0(s0)
float Vec3_Length_0060DA40(const Vec3* v);
}

// The smaller of the two; b if they cannot be compared.
// @fn 0x00489140 st0(s0,s1)
extern "C" float FloatMin_00489140(float a, float b)
{
    return b > a ? a : b;
}

// Scales the quaternion to length 1. No check for a zero length.
// @fn 0x004AB740 void(ecx)
extern "C" void Quat_t_Normalize_004AB740(Quat* self)
{
    float lengthSquared = (float)((double)self->x * self->x + (double)self->y * self->y
                                  + (double)self->z * self->z + (double)self->w * self->w);
    float length = (float)sqrt(lengthSquared);
    float inverse = (float)(1.0 / length);
    self->x = self->x * inverse;
    self->y = self->y * inverse;
    self->z = self->z * inverse;
    self->w = self->w * inverse;
}

// out = v / divisor, with w = 0. out is cleared first, so it must not be v.
// @fn 0x004AFA00 eax(s0,s1,s2)
extern "C" Vec4* VectorDivide_004AFA00(Vec4* out, const Vec3* v, float divisor)
{
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
    Vec3_Scale_0060D860((Vec3*)out, v, (float)(1.0 / divisor));
    return out;
}

// @fn 0x00402700 al(s0)
extern "C" uint8_t ClampTo1_127_00402700(int32_t value)
{
    if (value < 1)
        return 1;
    return (uint8_t)(value > 127 ? 127 : value);
}

// @fn 0x00402F80 al(s0)
extern "C" uint8_t ClampTo1_255_00402F80(int32_t value)
{
    if (value < 1)
        return 1;
    return (uint8_t)(value > 255 ? 255 : value);
}

// Volume that fades in a straight line from full at the source to 0 at the radius.
// Beyond the radius it goes negative; the callers reject that case only when bit 1 of the sound's flags is set.
// @fn 0x0041CEE1 st0(s0:b,s1:b,s2)
extern "C" float LinearFalloffVolume_0041CEE1(uint8_t volume, uint8_t radius, float distance)
{
    float range = (float)radius;
    float remaining = (float)((double)range - distance);
    float fraction = (float)((double)remaining / range);
    return (float)((double)fraction * volume);
}

// Random number from min to max.
// @fn 0x004DF850 st0(s0,s1)
extern "C" float RandomRange_004DF850(float min, float max)
{
    double random = RandomFloat_00401040();
    return (float)(((double)max - min) * random + min);
}

// Random number inside the range.
// @fn 0x004DF8C0 st0(ecx)
extern "C" float FloatRange_t_GetRandom_004DF8C0(const FloatRange* self)
{
    float min = self->min;
    float max = self->max;
    double random = RandomFloat_00401040();
    return (float)(((double)max - min) * random + min);
}

// Reads the two ends from the current ini line and puts them in order.
// @fn 0x004DF970 void(ecx,s0)
extern "C" void FloatRange_t_Read_004DF970(FloatRange* self, CIniFileHandler* ini)
{
    self->max = 0.0f;
    self->min = 0.0f;
    CIniFileHandler_ReadFloat2_0053B4C0(ini, &self->min, &self->max);
    if (self->min > self->max) {
        float oldMin = self->min;
        self->min = self->max;
        self->max = oldMin;
    }
}

// Writes the rotation at t (0..1) between the two to the matrix's 3x3 part.
// @fn 0x004F7490 void(ecx,s0,s1)
extern "C" void QuatBlend_GetMatrix_004F7490(const QuatBlend* self, Matrix* out, float t)
{
    Quat rotation;
    Quat_SlerpFromSetup_0057FD10(&rotation, &self->from, &self->to, &self->slerp, t);
    Quat_ToMatrix_0057FAB0(&rotation, out);
}

// Pitch of a direction in radians, negative when it points up.
// @fn 0x00512D90 st0(s0)
extern "C" float CalcPitch_00512D90(const Vec3* direction)
{
    float xSquared = (float)((double)direction->x * direction->x);
    float zSquared = (float)((double)direction->z * direction->z);
    float flatSquared = (float)((double)xSquared + zSquared);
    float flatLength = (float)sqrt(flatSquared);
    float y = direction->y;
    if (y == 0.0f && flatLength == 0.0f)
        return -0.0f;
    return -(float)atan2(y, flatLength);
}

// @fn 0x00512EA0 al(s0,s1,s2)
extern "C" bool IsNearlyEqual_00512EA0(float a, float b, float tolerance)
{
    float difference = (float)((double)a - b);
    return (float)fabs(difference) <= tolerance;
}

// Flattens the direction (y = 0) and makes it length 1, in place, then copies it to out.
// @fn 0x00512ED0 eax(s0,s1)
extern "C" Vec4* NormalizeFlat_00512ED0(Vec4* out, Vec4* direction)
{
    Vec3* flat = (Vec3*)direction;
    direction->y = 0.0f;
    if (!Vec3IsZero_0041A300(flat))
        Vec3_Scale_0060D860(flat, flat, (float)(1.0 / Vec3_Length_0060DA40(flat)));
    out->x = direction->x;
    out->y = direction->y;
    out->z = direction->z;
    out->w = direction->w;
    return out;
}

// out = self turned by the matrix's 3x3 part (no translation). out is cleared first, so it must not be self.
// @fn 0x00522EF0 eax(ecx,s0,s1)
extern "C" Vec4* Vec4_RotatedBy_00522EF0(const Vec4* self, Vec4* out, const Matrix* matrix)
{
    out->w = 0.0f;
    out->z = 0.0f;
    out->y = 0.0f;
    out->x = 0.0f;
    Vec3_RotateBy_00580390(out, self, matrix);
    return out;
}

// Swaps a and b if b is the smaller.
static void SortPair(float* a, float* b)
{
    if (*b < *a) {
        float smaller = *b;
        *b = *a;
        *a = smaller;
    }
}

// Sorts two box corners, axis by axis, into the minimum and the maximum corner.
// @fn 0x005314D0 void(s0,s1)
extern "C" void SortMinMax_005314D0(Vec3* min, Vec3* max)
{
    SortPair(&min->x, &max->x);
    SortPair(&min->y, &max->y);
    SortPair(&min->z, &max->z);
}

// Destroys the cylinder and, if bit 0 of flags is set, frees its memory.
// @fn 0x00536590 eax(ecx,s0:b)
extern "C" neo_Cylinder* Cylinder_ScalarDeletingDtor_00536590(neo_Cylinder* self, uint8_t flags)
{
    Sub_00584320(self);
    if (flags & 1)
        Mem_Free_00580EF0(self);
    return self;
}

// Random whole number from min up to max. The span counts as unsigned, so max must not be below min.
// @fn 0x0053D300 eax(s0,s1)
extern "C" int32_t RandomRangeInt_0053D300(int32_t min, int32_t max)
{
    double random = RandomFloat_00401040();
    uint32_t span = (uint32_t)max - (uint32_t)min;
    uint32_t offset = (uint32_t)(int64_t)((double)span * random);
    return (int32_t)(offset + (uint32_t)min);
}

// Signed distance of a point from the plane, positive on the side the normal points to.
// @fn 0x0057C750 st0(ecx,s0)
extern "C" float PlaneDistance_0057C750(const Vec3* point, const FxPlane_t* plane)
{
    float along = Vec3_Dot_0060D8E0((const Vec3*)plane->normal, point);
    return (float)((double)along - plane->distance);
}

// Sine of an angle in whole degrees.
// @fn 0x0057DB80 st0(s0)
extern "C" float SinF_0057DB80(int32_t degrees)
{
    float radians = (float)(degrees * 6.2831854820251465 / 360.0);
    return (float)sin(radians);
}

// Random number from min to max inclusive, one of 2048 evenly spaced values.
// @fn 0x0057DC70 st0(s0,s1)
extern "C" float RandomFloatInRange_0057DC70(float min, float max)
{
    float fraction = (float)((Random_00401000() & 0x7FF) / 2047.0);
    return (float)(((double)max - min) * fraction + min);
}

// @fn 0x0057DE70 al(s0,s1,s2)
extern "C" bool Vec4NearlyEqual_0057DE70(const Vec4* a, const Vec4* b, float tolerance)
{
    float dx = (float)((double)a->x - b->x);
    if (!((float)fabs(dx) <= tolerance))
        return false;
    float dy = (float)((double)a->y - b->y);
    if (!((float)fabs(dy) <= tolerance))
        return false;
    float dz = (float)((double)a->z - b->z);
    if (!((float)fabs(dz) <= tolerance))
        return false;
    return IsNearlyEqual_00512EA0(a->w, b->w, tolerance);
}

// Compass angle of a unit direction in degrees, 0..360: 0 along +z, 90 along +x.
// @fn 0x0057DF10 void(s0,s1:3)
extern "C" void AcosToDegrees360_0057DF10(float* outDegrees, Vec3 direction)
{
    float cosine = direction.z;
    if (cosine < -1.0f)
        cosine = -1.0f;
    else if (cosine > 1.0f)
        cosine = 1.0f;

    if (direction.x >= 0.0f)
        *outDegrees = (float)(ACos_004226E0(cosine) * 57.295780181884766);
    else
        *outDegrees = (float)(360.0 - ACos_004226E0(cosine) * 57.295780181884766);
}

// 1 / sqrt(x), or 0 when x is 0.
// @fn 0x0057E3D0 st0(s0)
extern "C" float InvSqrtSafe_0057E3D0(float x)
{
    float root = (float)sqrt(x);
    if (root == 0.0f)
        return 0.0f;
    return (float)(1.0 / root);
}

// self = a pure scaling matrix.
// @fn 0x0057E420 void(ecx,s0)
extern "C" void Matrix_SetScale_0057E420(Matrix* self, const Vec3* scale)
{
    Matrix_SetIdentity_0057E390(self);
    self->m[0][0] = scale->x;
    self->m[1][1] = scale->y;
    self->m[2][2] = scale->z;
}

// self = a pure rotation about the axis. The last column is left as it was.
// @fn 0x0057E440 void(ecx,s0,s1)
extern "C" void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec3* axis, float degrees)
{
    Quat rotation;
    Quat_t_SetAxisAngle_00494080(&rotation, axis, degrees);
    Quat_ToMatrix_0057FAB0(&rotation, self);
    self->m[3][2] = 0.0f;
    self->m[3][1] = 0.0f;
    self->m[3][0] = 0.0f;
}

// self = a pure translation matrix. The position's w is copied too.
// @fn 0x0057E480 void(ecx,s0)
extern "C" void Matrix_SetTranslate_0057E480(Matrix* self, const Vec4* position)
{
    Matrix_SetIdentity_0057E390(self);
    self->m[3][0] = position->x;
    self->m[3][1] = position->y;
    self->m[3][2] = position->z;
    self->m[3][3] = position->w;
}

// @fn 0x0057E6F0 void(ecx,s0)
extern "C" void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other)
{
    *self = *other;
}

// @fn 0x0057E710 void(ecx,s0)
extern "C" void Matrix_CopyTo_0057E710(const Matrix* self, Matrix* out)
{
    *out = *self;
}

// Determinant of the 3x3 matrix with rows (a b c), (d e f), (g h i).
// @fn 0x0057E810 st0(s0,s1,s2,s3,s4,s5,s6,s7,s8)
extern "C" float Determinant3x3_0057E810(float a, float b, float c, float d, float e, float f, float g, float h, float i)
{
    return (float)((double)b * f * g + (double)a * e * i + (double)c * d * h
                   - (double)a * f * h - (double)b * d * i - (double)c * e * g);
}

// self = self * other: other acts after the matrix's own transform.
// @fn 0x0057F590 void(ecx,s0)
extern "C" void Matrix_PostMultiply_0057F590(Matrix* self, const Matrix* other)
{
    Matrix_Multiply_00403418(self, self, other);
}

// self = other * self: other acts before the matrix's own transform.
// @fn 0x0057F5A0 void(ecx,s0)
extern "C" void Matrix_PreMultiply_0057F5A0(Matrix* self, const Matrix* other)
{
    Matrix_Multiply_00403418(self, other, self);
}
