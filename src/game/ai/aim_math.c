/* Modular unit ai/aim_math: Math_Vec3Scale. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Math_Vec3Scale(f32 *vec, f32 scale, void *out_vec) {
    Vec3f *dst = (Vec3f *)out_vec;

    dst->x = scale * vec[0];
    dst->y = scale * vec[1];
    dst->z = scale * vec[2];
}
