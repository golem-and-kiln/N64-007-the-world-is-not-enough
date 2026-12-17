/* Modular unit input/matrix: Matrix_SetRotationYF, Matrix_SetRotationYTranslateF, Matrix_SetRotationEulerF. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Matrix_SetRotationYF(void *mtx, f32 angle_rad) {
    f32 (*m)[4] = mtx;
    f32 cos_val = cosf(angle_rad);
    f32 sin_val = sinf(angle_rad);

    m[2][2] = cos_val;
    m[0][0] = cos_val;
    m[2][0] = sin_val;
    m[0][2] = -sin_val;
    m[2][3] = 0.0f;
    m[2][1] = 0.0f;
    m[1][3] = 0.0f;
    m[1][2] = 0.0f;
    m[1][0] = 0.0f;
    m[0][3] = 0.0f;
    m[0][1] = 0.0f;
    m[1][1] = 1.0f;
}

void Matrix_SetRotationYTranslateF(f32 *mtx, f32 x, f32 y, f32 z, void *angle_rad) {
    Matrix_SetRotationYF(mtx, Input_PtrBitsToF32(angle_rad));
    mtx[12] = x;
    mtx[13] = y;
    mtx[14] = z;
    mtx[15] = 1.0f;
}

void Matrix_SetRotationEulerF(void *mtx, f32 yaw, f32 pitch, f32 roll) {
    f32 (*m)[4] = mtx;
    f32 cos_yaw = cosf(yaw);
    f32 sin_yaw = sinf(yaw);
    f32 cos_roll = cosf(roll);
    f32 sin_roll = sinf(roll);
    f32 cos_pitch = cosf(pitch);
    f32 sin_pitch = sinf(pitch);
    f32 cy_sr = cos_yaw * sin_roll;
    f32 cr_sy = cos_roll * sin_yaw;
    f32 cr_cy = cos_roll * cos_yaw;
    f32 sr_sy = sin_roll * sin_yaw;
    f32 neg_cp = -cos_pitch;

    m[2][0] = sin_pitch;
    m[3][2] = 0.0f;
    m[3][1] = 0.0f;
    m[3][0] = 0.0f;
    m[2][3] = 0.0f;
    m[0][3] = 0.0f;
    m[1][3] = 0.0f;
    m[3][3] = 1.0f;
    m[0][0] = cos_pitch * cos_yaw;
    m[2][2] = cos_roll * cos_pitch;
    m[1][0] = neg_cp * sin_yaw;
    m[2][1] = neg_cp * sin_roll;
    m[0][1] = (cy_sr * sin_pitch) + cr_sy;
    m[0][2] = sr_sy - (cr_cy * sin_pitch);
    m[1][1] = cr_cy - (sr_sy * sin_pitch);
    m[1][2] = cy_sr + (cr_sy * sin_pitch);
}
