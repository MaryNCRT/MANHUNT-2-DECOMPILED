// Transforming arrays of points by a matrix.
#include "mh2/math.h"

// Transforms `count` points by `matrix` (row vectors, so row 3 is the translation). The input w is
// ignored and taken as 1; the output w is the full fourth column. `out` may be the same array as `in`.
// @fn 0x0060D950 void(s0,s1,s2,s3)
extern "C" void Vec3_TransformPointArray_0060D950(Vec4* out, const Vec4* in, int32_t count, const Matrix* matrix)
{
    const auto& m = matrix->m;

    for (int32_t i = 0; i < count; i++) {
        const Vec4& p = in[i];

        // All four are worked out before any is stored, so transforming in place is safe.
        Vec4 result;
        result.x = (float)((double)p.y * m[1][0] + (double)p.x * m[0][0] + (double)p.z * m[2][0] + m[3][0]);
        result.y = (float)((double)p.y * m[1][1] + (double)p.x * m[0][1] + (double)p.z * m[2][1] + m[3][1]);
        result.z = (float)((double)p.x * m[0][2] + (double)p.y * m[1][2] + (double)p.z * m[2][2] + m[3][2]);
        result.w = (float)((double)p.y * m[1][3] + (double)p.x * m[0][3] + (double)p.z * m[2][3] + m[3][3]);
        out[i] = result;
    }
}
