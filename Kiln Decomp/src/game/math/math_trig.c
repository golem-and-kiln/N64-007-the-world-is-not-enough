/* Modular unit math/math_trig: Math_Fabsf, Math_AbsS32, Math_SignS32 and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

f32 Math_Fabsf(f32 value) {
    return __builtin_fabsf(value);
}

s32 Math_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

s32 Math_SignS32(s32 value) {
    if (value != 0) {
        return (value >> 31) | 1;
    }
    return 0;
}

f32 Math_SqrtfSafe(f32 value) {
    if (value <= 0.0f) {
        return 0.0f;
    }
    return __builtin_sqrtf(value);
}

f32 Math_CosRadians(f32 radians) {
    f32 *sin_table = MathUtil_GetSinTable();
    u32 idx = ((u32)((s32)(radians * 651.8986f) - TWINE_TRIG_COS_OFFSET)) & TWINE_TRIG_MASK;
    return sin_table[idx];
}

f32 Math_SinRadians(f32 radians) {
    f32 *sin_table = MathUtil_GetSinTable();
    u32 idx = ((u32)(s32)(radians * 651.8986f)) & TWINE_TRIG_MASK;
    return sin_table[idx];
}

f32 Math_CosBinaryAngle(f32 binary_angle) {
    f32 *sin_table = MathUtil_GetSinTable();
    u32 idx = ((u32)((s32)binary_angle - TWINE_TRIG_COS_OFFSET)) & TWINE_TRIG_MASK;
    return sin_table[idx];
}

f32 Math_SinBinaryAngle(f32 binary_angle) {
    f32 *sin_table = MathUtil_GetSinTable();
    u32 idx = ((u32)(s32)binary_angle) & TWINE_TRIG_MASK;
    return sin_table[idx];
}

f32 Math_Tanf(f32 radians) {
    return (f32)tan((f64)radians);
}

f32 Math_Acosf(f32 value) {
    return (f32)acos((f64)value);
}

f32 Math_Asinf(f32 value) {
    return (f32)atan((f64)value);
}

f32 Math_Atan2f(f32 y, f32 x) {
    return (f32)atan2((f64)y, (f64)x);
}

f32 Math_Atan2Fast(f32 y, f32 x) {
    f32 abs_x;
    f32 abs_y;
    f32 angle;

    if (x == y) {
        angle = 0.7853982f;
        if (x == 0.0f) {
            angle = 0.0f;
        }
    } else {
        abs_x = (x < 0.0f) ? -x : x;
        abs_y = (y < 0.0f) ? -y : y;
        if (!(abs_y < abs_x)) {
            f32 ratio = abs_x / abs_y;

            angle = 1.5707964f - ((ratio * 1.06036f) - (ratio * ratio * 0.272123f));
        } else {
            f32 ratio = abs_y / abs_x;

            angle = (ratio * 1.06036f) - (ratio * ratio * 0.272123f);
        }
    }

    if (x < 0.0f) {
        angle = 3.1415927f - angle;
    }
    if (y < 0.0f) {
        angle = -angle;
    }
    return angle;
}

void Math_TransformGlobalPoint(void) {
    TwineGlobalTransformState *xf = MathUtil_GetGlobalTransform();

    xf->output.x = (xf->matrix.m[0][0] * xf->input.x) + (xf->matrix.m[0][1] * xf->input.y) +
                   (xf->matrix.m[0][2] * xf->input.z) + xf->translation.x;
    xf->output.y = (xf->matrix.m[1][0] * xf->input.x) + (xf->matrix.m[1][1] * xf->input.y) +
                   (xf->matrix.m[1][2] * xf->input.z) + xf->translation.y;
    xf->output.z = (xf->matrix.m[2][0] * xf->input.x) + (xf->matrix.m[2][1] * xf->input.y) +
                   (xf->matrix.m[2][2] * xf->input.z) + xf->translation.z;
}

void Math_SetGlobalMatrix(void *matrix) {
    TwineMat3x3 *src = matrix;
    TwineGlobalTransformState *xf = MathUtil_GetGlobalTransform();

    xf->matrix = *src;
}

void Math_SetGlobalTranslation(void *matrix) {
    TwineMatrix4x3Data *src = matrix;
    TwineGlobalTransformState *xf = MathUtil_GetGlobalTransform();

    xf->translation = src->translation;
}

void Math_Matrix3x3FromEulerYXZ(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sx = sin_table[(u32)angles->x & TWINE_TRIG_MASK];
    f32 cx = sin_table[(u32)(angles->x - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sy = sin_table[(u32)angles->y & TWINE_TRIG_MASK];
    f32 cy = sin_table[(u32)(angles->y - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 cx_cy = cx * cy;
    f32 sx_ncy = sx * -cy;

    out->m[0][2] = cy;
    out->m[0][0] = sy * sz;
    out->m[2][2] = sx * sy;
    out->m[0][1] = sy * -cz;
    out->m[1][2] = -cx * sy;
    out->m[1][0] = (cx_cy * sz) + (sx * cz);
    out->m[1][1] = (sx * sz) - (cx_cy * cz);
    out->m[2][0] = (sx_ncy * sz) + (cx * cz);
    out->m[2][1] = (cx * sz) - (sx_ncy * cz);
}

void Math_Matrix3x3FromEulerYXZInv(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sx = sin_table[(u32)angles->x & TWINE_TRIG_MASK];
    f32 cx = sin_table[(u32)(angles->x - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sy = sin_table[(u32)angles->y & TWINE_TRIG_MASK];
    f32 cy = sin_table[(u32)(angles->y - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 cx_cy = cx * cy;
    f32 sx_ncy = sx * -cy;

    out->m[0][2] = cy;
    out->m[0][0] = sy * sz;
    out->m[2][2] = sx * sy;
    out->m[0][1] = sy * -cz;
    out->m[1][2] = -cx * sy;
    out->m[1][0] = (cx_cy * sz) + (sx * cz);
    out->m[1][1] = (sx * sz) - (cx_cy * cz);
    out->m[2][0] = (sx_ncy * sz) + (cx * cz);
    out->m[2][1] = (cx * sz) - (sx_ncy * cz);
}

void Math_Matrix3x3FromEulerZYX(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sx = sin_table[(u32)angles->x & TWINE_TRIG_MASK];
    f32 cx = sin_table[(u32)(angles->x - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sy = sin_table[(u32)angles->y & TWINE_TRIG_MASK];
    f32 cy = sin_table[(u32)(angles->y - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz_cy = sz * cy;
    f32 cz_cy = cz * cy;

    out->m[2][0] = -cy;
    out->m[0][0] = sz * sy;
    out->m[1][0] = cz * sy;
    out->m[2][1] = sy * cx;
    out->m[2][2] = sy * sx;
    out->m[0][1] = (sz_cy * cx) - (cz * sx);
    out->m[0][2] = (sz_cy * sx) + (cz * cx);
    out->m[1][1] = (cz_cy * cx) + (sz * sx);
    out->m[1][2] = (cz_cy * sx) - (sz * cx);
}

void Math_Matrix3x3FromEulerTrig(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 rx = (f32)angles->x * 0.0015339808f;
    f32 ry = (f32)angles->y * 0.0015339808f;
    f32 rz = (f32)angles->z * 0.0015339808f;
    f32 cx = cosf(rx);
    f32 sx = sinf(rx);
    f32 cy = cosf(ry);
    f32 sy = sinf(ry);
    f32 cz = cosf(rz);
    f32 sz = sinf(rz);
    f32 cz_sy = cz * sy;
    f32 sz_sy = sz * sy;

    out->m[2][0] = -sy;
    out->m[0][0] = cz * cy;
    out->m[1][0] = sz * cy;
    out->m[2][1] = cy * sx;
    out->m[2][2] = cy * cx;
    out->m[0][1] = (cz_sy * sx) - (sz * cx);
    out->m[0][2] = (cz_sy * cx) + (sz * sx);
    out->m[1][1] = (sz_sy * sx) + (cz * cx);
    out->m[1][2] = (sz_sy * cx) - (cz * sx);
}

void Math_Matrix3x3FromEulerZXY(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sx = sin_table[(u32)angles->x & TWINE_TRIG_MASK];
    f32 cx = sin_table[(u32)(angles->x - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sy = sin_table[(u32)angles->y & TWINE_TRIG_MASK];
    f32 cy = sin_table[(u32)(angles->y - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz_cy = sz * cy;
    f32 cz_cy = cz * cy;

    out->m[2][0] = -cy;
    out->m[0][0] = sz * sy;
    out->m[1][0] = cz * sy;
    out->m[2][1] = sy * cx;
    out->m[2][2] = sy * sx;
    out->m[0][1] = (sz_cy * cx) - (cz * sx);
    out->m[0][2] = (sz_cy * sx) + (cz * cx);
    out->m[1][1] = (cz_cy * cx) + (sz * sx);
    out->m[1][2] = (cz_cy * sx) - (sz * cx);
}

void Math_Matrix3x3FromEulerXZ(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sx = sin_table[(u32)angles->x & TWINE_TRIG_MASK];
    f32 cx = sin_table[(u32)(angles->x - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];

    out->m[0][2] = 0.0f;
    out->m[0][0] = sz;
    out->m[2][2] = sx;
    out->m[0][1] = -cz;
    out->m[1][2] = -cx;
    out->m[1][0] = sx * cz;
    out->m[1][1] = sx * sz;
    out->m[2][0] = cx * cz;
    out->m[2][1] = sz * cx;
}

void Math_Matrix3x3FromEulerYZ(void *angles_s16, void *matrix_out) {
    Vec3s *angles = angles_s16;
    TwineMat3x3 *out = matrix_out;
    f32 *sin_table = MathUtil_GetSinTable();
    f32 sy = sin_table[(u32)angles->y & TWINE_TRIG_MASK];
    f32 cy = sin_table[(u32)(angles->y - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];
    f32 sz = sin_table[(u32)angles->z & TWINE_TRIG_MASK];
    f32 cz = sin_table[(u32)(angles->z - TWINE_TRIG_COS_OFFSET) & TWINE_TRIG_MASK];

    out->m[1][2] = 0.0f;
    out->m[0][2] = cy;
    out->m[1][0] = cz;
    out->m[1][1] = sz;
    out->m[2][2] = sy;
    out->m[0][0] = sy * sz;
    out->m[2][1] = cy * cz;
    out->m[0][1] = -sy * cz;
    out->m[2][0] = -sz * cy;
}

void Math_Matrix3x3MultiplyInPlace(void *mat_a, void *mat_b) {
    TwineMat3x3 *a = mat_a;
    TwineMat3x3 *b = mat_b;
    TwineMat3x3 prod;
    s32 row;
    s32 col;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            prod.m[row][col] = (a->m[row][0] * b->m[0][col]) +
                               (a->m[row][1] * b->m[1][col]) +
                               (a->m[row][2] * b->m[2][col]);
        }
    }
    *b = prod;
}

void Math_Matrix3x3Multiply(void *mat_a, void *mat_b, void *mat_out) {
    TwineMat3x3 *a = mat_a;
    TwineMat3x3 *b = mat_b;
    TwineMat3x3 *out = mat_out;
    s32 row;
    s32 col;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            out->m[row][col] = (a->m[row][0] * b->m[0][col]) +
                               (a->m[row][1] * b->m[1][col]) +
                               (a->m[row][2] * b->m[2][col]);
        }
    }
}

void Math_Matrix3x3TransformVec3(void *matrix, void *vec_in, void *vec_out) {
    TwineMat3x3 *mat = matrix;
    Vec3f *in = vec_in;
    Vec3f *out = vec_out;
    f32 x = in->x;
    f32 y = in->y;
    f32 z = in->z;

    out->x = (mat->m[0][0] * x) + (mat->m[0][1] * y) + (mat->m[0][2] * z);
    out->y = (mat->m[1][0] * x) + (mat->m[1][1] * y) + (mat->m[1][2] * z);
    out->z = (mat->m[2][0] * x) + (mat->m[2][1] * y) + (mat->m[2][2] * z);
}

void Math_Matrix3x3TransformVec3InPlace(void *matrix, void *vec) {
    TwineMat3x3 *mat = matrix;
    Vec3f *v = vec;
    f32 x = v->x;
    f32 y = v->y;
    f32 z = v->z;

    v->x = (mat->m[0][0] * x) + (mat->m[0][1] * y) + (mat->m[0][2] * z);
    v->y = (mat->m[1][0] * x) + (mat->m[1][1] * y) + (mat->m[1][2] * z);
    v->z = (mat->m[2][0] * x) + (mat->m[2][1] * y) + (mat->m[2][2] * z);
}

void Math_Matrix3x3RotateVec3(void *matrix, void *vec_in, void *vec_out) {
    TwineMat3x3 *mat = matrix;
    Vec3f *in = vec_in;
    Vec3f *out = vec_out;
    f32 x = in->x;
    f32 y = in->y;
    f32 z = in->z;

    out->x = (mat->m[0][0] * x) + (mat->m[0][1] * y) + (mat->m[0][2] * z);
    out->y = (mat->m[1][0] * x) + (mat->m[1][1] * y) + (mat->m[1][2] * z);
    out->z = (mat->m[2][0] * x) + (mat->m[2][1] * y) + (mat->m[2][2] * z);
}

void Math_Matrix3x3RotateVec3InPlace(void *matrix, void *vec) {
    TwineMat3x3 *mat = matrix;
    Vec3f *v = vec;
    f32 x = v->x;
    f32 y = v->y;
    f32 z = v->z;

    v->x = (mat->m[0][0] * x) + (mat->m[0][1] * y) + (mat->m[0][2] * z);
    v->y = (mat->m[1][0] * x) + (mat->m[1][1] * y) + (mat->m[1][2] * z);
    v->z = (mat->m[2][0] * x) + (mat->m[2][1] * y) + (mat->m[2][2] * z);
}
