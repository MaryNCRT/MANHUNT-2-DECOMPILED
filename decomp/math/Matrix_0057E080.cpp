// 4x4 matrix products, inverse and clean-up, and the matrix to angles / quaternion conversions.
// Matrices act on row vectors: out = v * M, translation in the last row.
#include "mh2/crt.h"
#include "mh2/math.h"

extern "C" {
// @abi 0x0057E3D0 st0(s0)
float InvSqrtSafe_0057E3D0(float x);
// @abi 0x0057E6F0 void(ecx,s0)
void Matrix_Assign_0057E6F0(Matrix* self, const Matrix* other);
// @abi 0x0057E710 void(ecx,s0)
void Matrix_CopyTo_0057E710(const Matrix* self, Matrix* out);
// @abi 0x0057E810 st0(s0,s1,s2,s3,s4,s5,s6,s7,s8)
float Determinant3x3_0057E810(float a, float b, float c, float d, float e, float f, float g, float h, float i);
// @abi 0x0057E880 st0(ecx)
float Matrix_Determinant_0057E880(const Matrix* self);
}

// atan2 that gives 0 when both arguments are 0.
static float AngleOf(float y, float x)
{
    if (y == 0.0f && x == 0.0f)
        return 0.0f;
    return (float)atan2(y, x);
}

// Stores an angle, moved from -pi..pi to 0..2pi.
static void StorePositiveAngle(float* out, float angle)
{
    *out = angle;
    if (angle < 0.0f)
        *out = (float)(angle + 6.2831854820251465);
}

// Splits the rotation into angles in radians, 0..2pi: about z, then x, then y (the heading).
// @fn 0x0057E080 void(ecx,s0,s1,s2)
extern "C" void Matrix_GetEulerAngles_0057E080(const Matrix* self, float* outZ, float* outX, float* outY)
{
    const float (*m)[4] = self->m;

    StorePositiveAngle(outZ, AngleOf(m[0][1], m[1][1]));

    // Undo the z rotation; the two other angles can then be read off directly.
    // Both are taken before outX is written: callers may pass one variable for several angles.
    float sinZ = (float)sin(*outZ);
    float cosZ = (float)cos(*outZ);

    float cosX = (float)((double)m[1][1] * cosZ + (double)sinZ * m[0][1]);
    StorePositiveAngle(outX, AngleOf(-m[2][1], cosX));

    float sinY = (float)-((double)m[0][2] * cosZ - (double)m[1][2] * sinZ);
    float cosY = (float)((double)m[0][0] * cosZ - (double)m[1][0] * sinZ);
    StorePositiveAngle(outY, AngleOf(sinY, cosY));
}

// self = transpose of (b * a). Writes straight into self, so self must be neither a nor b.
// @fn 0x0057E4D0 void(ecx,s0,s1)
extern "C" void Matrix_MultiplyTransposed_0057E4D0(Matrix* self, const Matrix* a, const Matrix* b)
{
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            self->m[row][column] = (float)((double)a->m[0][row] * b->m[column][0]
                                           + (double)a->m[1][row] * b->m[column][1]
                                           + (double)a->m[2][row] * b->m[column][2]
                                           + (double)a->m[3][row] * b->m[column][3]);
        }
    }
}

// Determinant of what is left of the matrix without one row and one column.
static float Minor(const Matrix* matrix, int skippedRow, int skippedColumn)
{
    float left[9];
    int count = 0;
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            if (row != skippedRow && column != skippedColumn)
                left[count++] = matrix->m[row][column];
        }
    }
    return Determinant3x3_0057E810(left[0], left[1], left[2], left[3], left[4], left[5], left[6], left[7], left[8]);
}

// self = inverse of any source matrix, from its cofactors. Left alone when source has no inverse.
// self must not be source: the entries are written while source is still being read.
// @fn 0x0057E9F0 void(ecx,s0)
extern "C" void Matrix_SetInverseOf_0057E9F0(Matrix* self, const Matrix* source)
{
    float determinant = Matrix_Determinant_0057E880(source);
    if (determinant == 0.0f)
        return;

    float scale = (float)(1.0 / determinant);
    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            double cofactor = Minor(source, row, column);
            if ((row + column) & 1)
                cofactor = -cofactor;
            self->m[column][row] = (float)(cofactor * scale);
        }
    }
}

// Scales the upper three entries of a column to length 1.
static void NormaliseColumn(Matrix* matrix, int column)
{
    float* x = &matrix->m[0][column];
    float* y = &matrix->m[1][column];
    float* z = &matrix->m[2][column];
    float scale = InvSqrtSafe_0057E3D0((float)((double)*x * *x + (double)*y * *y + (double)*z * *z));
    *x = (float)((double)*x * scale);
    *y = (float)((double)*y * scale);
    *z = (float)((double)*z * scale);
}

// Dot product of the upper three entries of two columns.
static float DotColumns(const Matrix* matrix, int a, int b)
{
    return (float)((double)matrix->m[0][a] * matrix->m[0][b]
                   + (double)matrix->m[1][a] * matrix->m[1][b]
                   + (double)matrix->m[2][a] * matrix->m[2][b]);
}

// self = source with its rotation part made clean again: columns of length 1 at right angles
// (Gram-Schmidt, starting from the first column). self may be source.
// @fn 0x0057EF20 void(ecx,s0)
extern "C" void Matrix_Orthonormalise_0057EF20(Matrix* self, const Matrix* source)
{
    Matrix clean;
    Matrix_CopyTo_0057E710(source, &clean);

    NormaliseColumn(&clean, 0);

    float along0 = DotColumns(&clean, 0, 1);
    for (int row = 0; row < 3; row++)
        clean.m[row][1] = (float)(clean.m[row][1] - (double)along0 * clean.m[row][0]);
    NormaliseColumn(&clean, 1);

    float along1 = DotColumns(&clean, 1, 2);
    along0 = DotColumns(&clean, 0, 2);
    for (int row = 0; row < 3; row++) {
        clean.m[row][2] = (float)(clean.m[row][2] - ((double)along1 * clean.m[row][1]
                                                     + (double)along0 * clean.m[row][0]));
    }
    NormaliseColumn(&clean, 2);

    Matrix_Assign_0057E6F0(self, &clean);
}

// self = a * b: a acts first, then b. self may be a or b.
// The corner entry [3][3] of both is taken as 1, whatever it holds.
// @fn 0x00403418 void(ecx,s0,s1)
extern "C" void Matrix_Multiply_00403418(Matrix* self, const Matrix* a, const Matrix* b)
{
    Matrix first = {};
    Matrix second = {};
    Matrix_Assign_0057E6F0(&first, a);
    Matrix_Assign_0057E6F0(&second, b);
    first.m[3][3] = 1.0f;
    second.m[3][3] = 1.0f;

    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            self->m[row][column] = (float)((double)first.m[row][0] * second.m[0][column]
                                           + (double)first.m[row][1] * second.m[1][column]
                                           + (double)first.m[row][2] * second.m[2][column]
                                           + (double)first.m[row][3] * second.m[3][column]);
        }
    }
}

// Quaternion of the matrix's rotation part.
// @fn 0x0057F770 void(ecx,s0)
extern "C" void Quat_SetFromMatrix_0057F770(Quat* self, const Matrix* matrix)
{
    float m[3][3];
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++)
            m[row][column] = matrix->m[row][column];
    }

    float trace = (float)((double)m[1][1] + m[0][0] + m[2][2]);
    if (trace > 0.0f) {
        float root = (float)sqrt((float)(trace + 1.0));
        self->w = (float)(root * 0.5);
        float scale = (float)(0.5 / root);
        self->x = (float)(((double)m[1][2] - m[2][1]) * scale);
        self->y = (float)(((double)m[2][0] - m[0][2]) * scale);
        self->z = (float)(((double)m[0][1] - m[1][0]) * scale);
        return;
    }

    // w would be too small to divide by: start from the largest of x, y and z instead.
    static const int next[3] = {1, 2, 0};
    int i = 0;
    if (m[0][0] < m[1][1])
        i = 1;
    if (m[i][i] < m[2][2])
        i = 2;
    int j = next[i];
    int k = next[j];

    float q[4];
    float scale = (float)sqrt((float)(m[i][i] - ((double)m[k][k] + m[j][j]) + 1.0));
    q[i] = (float)(scale * 0.5);
    if (scale != 0.0f)
        scale = (float)(0.5 / scale);
    q[3] = (float)(((double)m[j][k] - m[k][j]) * scale);
    q[j] = (float)(((double)m[i][j] + m[j][i]) * scale);
    q[k] = (float)(((double)m[i][k] + m[k][i]) * scale);

    self->x = q[0];
    self->y = q[1];
    self->z = q[2];
    self->w = q[3];
}
