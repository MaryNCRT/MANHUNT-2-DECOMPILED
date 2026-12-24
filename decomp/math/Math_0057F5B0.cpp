// Matrix, quaternion and vector helpers. Matrices act on row vectors: out = v * M.
#include "mh2/crt.h"
#include "mh2/math.h"

// What QuatSlerpSetup works out once per pair of quaternions.
struct QuatSlerpState {
    float angle;            // between the two; 0 means "too close, just use the target"
    float inverseSin;       // 1 / sin(angle)
    bool negateTarget;      // take the short way round
};
MH2_SIZE(QuatSlerpState, 12);

extern "C" {
// @abi 0x00401000 eax()
int32_t Random_00401000();
// @abi 0x0057E420 void(ecx,s0)
void Matrix_SetScale_0057E420(Matrix* self, const Vec3* scale);
// @abi 0x0057E440 void(ecx,s0,s1)
void Matrix_SetRotateAxisAngle_0057E440(Matrix* self, const Vec3* axis, float angle);
// @abi 0x0057F590 void(ecx,s0)
void Matrix_PostMultiply_0057F590(Matrix* self, const Matrix* other);
// @abi 0x0057F5A0 void(ecx,s0)
void Matrix_PreMultiply_0057F5A0(Matrix* self, const Matrix* other);
// @abi 0x0057FC50 void(s0,s1,s2)
void QuatSlerpSetup_0057FC50(const Quat* from, const Quat* to, QuatSlerpState* state);
// @abi 0x0057FD10 void(ecx,s0,s1,s2,s3)
void Quat_SlerpFromSetup_0057FD10(Quat* self, const Quat* from, const Quat* to, const QuatSlerpState* state, float t);
}

// self = scaling * self: the scale acts before the matrix's own transform, so its translation is unchanged.
// @fn 0x0057F5B0 void(ecx,s0)
extern "C" void Matrix_Scale_0057F5B0(Matrix* self, const Vec3* scale)
{
    Matrix scaling = {};
    scaling.m[3][3] = 1.0f;
    Matrix_SetScale_0057E420(&scaling, scale);
    Matrix_PreMultiply_0057F5A0(self, &scaling);
}

// self = self * rotation: the rotation acts after the matrix's own transform, so its translation turns too.
// @fn 0x0057F620 void(ecx,s0,s1)
extern "C" void Matrix_PreRotate_0057F620(Matrix* self, const Vec3* axis, float angle)
{
    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;
    Matrix_SetRotateAxisAngle_0057E440(&rotation, axis, angle);
    Matrix_PostMultiply_0057F590(self, &rotation);
}

// self = rotation * self: the rotation acts before the matrix's own transform, so its translation is unchanged.
// @fn 0x0057F6A0 void(ecx,s0,s1)
extern "C" void Matrix_Rotate_0057F6A0(Matrix* self, const Vec3* axis, float angle)
{
    Matrix rotation = {};
    rotation.m[3][3] = 1.0f;
    Matrix_SetRotateAxisAngle_0057E440(&rotation, axis, angle);
    Matrix_PreMultiply_0057F5A0(self, &rotation);
}

// Hamilton product a * b. Written in place step by step, so self must not be a or b.
// @fn 0x0057FBC0 void(ecx,s0,s1)
extern "C" void Quat_SetProduct_0057FBC0(Quat* self, const Quat* a, const Quat* b)
{
    // Cross product of the vector parts.
    self->x = (float)((double)a->y * b->z - (double)a->z * b->y);
    self->y = (float)((double)a->z * b->x - (double)a->x * b->z);
    self->z = (float)((double)a->x * b->y - (double)b->x * a->y);

    // Plus each vector part times the other's w.
    self->x = (float)((double)b->w * a->x + (double)b->x * a->w + self->x);
    self->y = (float)((double)b->w * a->y + (double)b->y * a->w + self->y);
    self->z = (float)((double)b->w * a->z + (double)a->w * b->z + self->z);

    self->w = (float)((double)b->w * a->w
                      - ((double)a->x * b->x + (double)b->y * a->y + (double)a->z * b->z));
}

// Spherical interpolation from one rotation to another, t = 0..1.
// @fn 0x0057FEC0 void(ecx,s0,s1,s2)
extern "C" void Quat_Slerp_0057FEC0(Quat* self, const Quat* from, const Quat* to, float t)
{
    QuatSlerpState state = {0.0f, 0.0f, false};
    QuatSlerpSetup_0057FC50(from, to, &state);
    Quat_SlerpFromSetup_0057FD10(self, from, to, &state, t);
}

// Rotates v by the matrix's 3x3 part; w is copied. self may be v.
// @fn 0x00580390 void(ecx,s0,s1)
extern "C" void Vec3_RotateBy_00580390(Vec4* self, const Vec4* v, const Matrix* matrix)
{
    const float (*m)[4] = matrix->m;
    Vec4 result;
    result.x = (float)((double)m[1][0] * v->y + (double)v->x * m[0][0] + (double)m[2][0] * v->z);
    result.y = (float)((double)m[0][1] * v->x + (double)m[1][1] * v->y + (double)m[2][1] * v->z);
    result.z = (float)((double)m[0][2] * v->x + (double)m[1][2] * v->y + (double)m[2][2] * v->z);
    result.w = v->w;
    *self = result;
}

// Transforms the point v (its w counts as 1) by the whole matrix. self may be v.
// @fn 0x00580410 void(ecx,s0,s1)
extern "C" void Vec3_TransformBy_00580410(Vec4* self, const Vec4* v, const Matrix* matrix)
{
    const float (*m)[4] = matrix->m;
    Vec4 result;
    result.x = (float)((double)m[1][0] * v->y + (double)v->x * m[0][0] + (double)m[2][0] * v->z + m[3][0]);
    result.y = (float)((double)m[0][1] * v->x + (double)m[1][1] * v->y + (double)m[2][1] * v->z + m[3][1]);
    result.z = (float)((double)m[0][2] * v->x + (double)m[1][2] * v->y + (double)m[2][2] * v->z + m[3][2]);
    result.w = (float)((double)m[0][3] * v->x + (double)m[1][3] * v->y + (double)m[2][3] * v->z + m[3][3]);
    *self = result;
}

// Transforms an array of points. out may be the same array as in.
// @fn 0x005804B0 void(s0,s1,s2,s3)
extern "C" void TransformPoints_005804B0(Vec4* out, const Vec4* in, uint32_t count, const Matrix* matrix)
{
    for (uint32_t i = 0; i < count; i++)
        Vec3_TransformBy_00580410(&out[i], &in[i], matrix);
}

// Random number from min to max inclusive, one of 1024 evenly spaced values.
// @fn 0x005EA4C0 st0(s0,s1)
extern "C" float RandomRange_005EA4C0(float min, float max)
{
    float fraction = (float)((Random_00401000() & 0x3FF) / 1023.0);
    return (float)(((double)max - min) * fraction + min);
}

// out = a + (b - a) * t
// @fn 0x005F7E10 void(s0,s1,s2,s3)
extern "C" void LerpVec4_005F7E10(const Vec4* a, const Vec4* b, float t, Vec4* out)
{
    float s = (float)(1.0 - t);
    out->w = (float)((double)a->w * s + (double)b->w * t);
    out->x = (float)((double)a->x * s + (double)b->x * t);
    out->y = (float)((double)a->y * s + (double)b->y * t);
    out->z = (float)((double)a->z * s + (double)b->z * t);
}

// out = a * scale
// @fn 0x0060D860 void(s0,s1,s2)
extern "C" void Vec3_Scale_0060D860(Vec3* out, const Vec3* a, float scale)
{
    out->x = a->x * scale;
    out->y = a->y * scale;
    out->z = a->z * scale;
}

// out = a * scale, all four components
// @fn 0x0060D890 void(s0,s1,s2)
extern "C" void Vec4_Scale_0060D890(Vec4* out, const Vec4* a, float scale)
{
    out->x = a->x * scale;
    out->y = a->y * scale;
    out->z = a->z * scale;
    out->w = a->w * scale;
}

// @fn 0x0060D8E0 st0(s0,s1)
extern "C" float Vec3_Dot_0060D8E0(const Vec3* a, const Vec3* b)
{
    return (float)((double)a->y * b->y + (double)a->x * b->x + (double)a->z * b->z);
}

// out = a x b. Each component is stored before the next is read, so out must not be a or b.
// @fn 0x0060D910 void(s0,s1,s2)
extern "C" void Vec3_Cross_0060D910(Vec3* out, const Vec3* a, const Vec3* b)
{
    out->x = (float)((double)a->y * b->z - (double)a->z * b->y);
    out->y = (float)((double)a->z * b->x - (double)a->x * b->z);
    out->z = (float)((double)b->y * a->x - (double)b->x * a->y);
}

// @fn 0x0060DA40 st0(s0)
extern "C" float Vec3_Length_0060DA40(const Vec3* v)
{
    return (float)sqrt(Vec3_Dot_0060D8E0(v, v));
}
