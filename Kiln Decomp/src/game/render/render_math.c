/* Modular unit render/render_math: Math_IsWithinTolerance, Math_Solve3x3LinearSystem, Math_EvaluatePolynomial. */

#include "game_api.h"
#include "render/models_and_anim.h"

s32 Math_IsWithinTolerance(f32 value, f32 target, f32 tolerance) {
    s32 inside = 0;
    if (((target - tolerance) <= value) && (value <= (target + tolerance))) {
        inside = 1;
    }
    return inside;
}

s32 Math_Solve3x3LinearSystem(void * rhs_vec, s32 col_x, s32 col_y, s32 col_z, void * out_vec) {
    Vec3f *pt = Render_PtrAsVec3f(rhs_vec);
    Vec3f *dir = Render_PtrAsVec3f(out_vec);
    Vec3f *tri[3];
    u32 prev = 2U;
    u32 i;

    tri[0] = Render_S32AsVec3f(col_x);
    tri[1] = Render_S32AsVec3f(col_y);
    tri[2] = Render_S32AsVec3f(col_z);

    for (i = 0U; i < 3U; i++) {
        f32 ex = tri[i]->x - tri[prev]->x;
        f32 ey = tri[i]->y - tri[prev]->y;
        f32 ez = tri[i]->z - tri[prev]->z;
        f32 nx = (ey * dir->z) - (ez * dir->y);
        f32 ny = (ez * dir->x) - (ex * dir->z);
        f32 nz = (ex * dir->y) - (ey * dir->x);
        f32 rx = pt->x - tri[i]->x;
        f32 ry = pt->y - tri[i]->y;
        f32 rz = pt->z - tri[i]->z;

        if (((rx * nx) + (ry * ny) + (rz * nz)) > 0.0f) {
            return 0;
        }
        prev = i;
    }
    return 1;
}

s32 Math_EvaluatePolynomial(s32 degree, f32 * x_samples, f32 * y_samples, f32 x_eval, f32 unused_eps) {
    s32 prev = degree - 1;
    s32 inside = 0;
    s32 i;

    for (i = 0; i < degree; i++) {
        f32 yi = y_samples[i];
        f32 yp = y_samples[prev];

        if (((yi <= unused_eps) && (unused_eps < yp)) ||
            ((yp <= unused_eps) && (unused_eps < yi))) {
            f32 xi = x_samples[i];
            if (x_eval < ((((x_samples[prev] - xi) * (unused_eps - yi)) / (yp - yi)) + xi)) {
                inside = (inside == 0) ? 1 : 0;
            }
        }
        prev = i;
    }
    return inside;
}
