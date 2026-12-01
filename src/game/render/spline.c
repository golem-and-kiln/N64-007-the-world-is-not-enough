/* Modular unit render/spline: Spline_EvaluateHermite, Spline_InitCubicForwardDiff, Spline_StepCubicForwardDiff. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Spline_EvaluateHermite(void * p0, void * p1, void * t0, void * t1, f32 u, void * out_pos) {
    Vec3f *v0 = Render_PtrAsVec3f(p0);
    Vec3f *v1 = Render_PtrAsVec3f(p1);
    Vec3f *v2 = Render_PtrAsVec3f(t0);
    Vec3f *v3 = Render_PtrAsVec3f(t1);
    Vec3f *out = Render_PtrAsVec3f(out_pos);
    f32 u2 = u * u;
    f32 u3 = u * u2;
    f32 x1 = v1->x;
    f32 x2 = v2->x;
    f32 x0 = v0->x;
    f32 x3 = v3->x;
    f32 y1 = v1->y;
    f32 y2 = v2->y;
    f32 y0 = v0->y;
    f32 y3 = v3->y;
    f32 z1 = v1->z;
    f32 z2 = v2->z;
    f32 z0 = v0->z;
    f32 z3 = v3->z;

    out->x = (((2.0f * x1) + (u * (x2 - x0)) + (u2 * ((((2.0f * x0) - (x1 * 5.0f)) + (x2 * 4.0f)) - x3)) + (u3 * ((((x1 * 3.0f) - (x2 * 3.0f)) + x3) - x0))) * 0.5f);
    out->y = (((2.0f * y1) + (u * (y2 - y0)) + (u2 * ((((2.0f * y0) - (y1 * 5.0f)) + (y2 * 4.0f)) - y3)) + (u3 * ((((y1 * 3.0f) - (y2 * 3.0f)) + y3) - y0))) * 0.5f);
    out->z = (((2.0f * z1) + (u * (z2 - z0)) + (u2 * ((((2.0f * z0) - (z1 * 5.0f)) + (z2 * 4.0f)) - z3)) + (u3 * ((((z1 * 3.0f) - (z2 * 3.0f)) + z3) - z0))) * 0.5f);
}

void Spline_InitCubicForwardDiff(void * p0, void * p1, void * p2, void * p3, s32 step_count, void * out_state) {
    Vec3f *v0 = Render_PtrAsVec3f(p0);
    Vec3f *v1 = Render_PtrAsVec3f(p1);
    Vec3f *v2 = Render_PtrAsVec3f(p2);
    Vec3f *v3 = Render_PtrAsVec3f(p3);
    RenderSplineState *st = Render_PtrAsSplineState(out_state);
    f32 inv_n = 1.0f / (f32)step_count;
    f32 inv_n2 = inv_n * inv_n;
    f32 inv_n3 = inv_n * inv_n2;

    f32 ax0 = v0->x;
    f32 ax1 = v1->x;
    f32 ax2 = v2->x;
    f32 hx0 = ax0 * -0.5f;
    f32 hx3 = v3->x * 0.5f;
    f32 cx = (((ax0 - (ax1 * 2.5f)) + (2.0f * ax2)) - hx3) * inv_n2;
    f32 dx = (((hx0 + (ax1 * 1.5f)) - (ax2 * 1.5f)) + hx3) * inv_n3;
    f32 dx6 = dx * 6.0f;

    f32 ay0 = v0->y;
    f32 ay1 = v1->y;
    f32 ay2 = v2->y;
    f32 hy0 = ay0 * -0.5f;
    f32 hy3 = v3->y * 0.5f;
    f32 cy = (((ay0 - (ay1 * 2.5f)) + (2.0f * ay2)) - hy3) * inv_n2;
    f32 dy = (((hy0 + (ay1 * 1.5f)) - (ay2 * 1.5f)) + hy3) * inv_n3;
    f32 dy6 = dy * 6.0f;

    f32 az0 = v0->z;
    f32 az1 = v1->z;
    f32 az2 = v2->z;
    f32 hz0 = az0 * -0.5f;
    f32 hz3 = v3->z * 0.5f;
    f32 cz = (((az0 - (az1 * 2.5f)) + (2.0f * az2)) - hz3) * inv_n2;
    f32 dz = (((hz0 + (az1 * 1.5f)) - (az2 * 1.5f)) + hz3) * inv_n3;
    f32 dz6 = dz * 6.0f;

    st->step_count = step_count;
    st->x = ax1;
    st->y = ay1;
    st->z = az1;

    st->dx = dx + cx + ((hx0 + (ax2 * 0.5f)) * inv_n);
    st->dddx = dx6;
    st->ddx = dx6 + (2.0f * cx);

    st->dy = dy + cy + ((hy0 + (ay2 * 0.5f)) * inv_n);
    st->dddy = dy6;
    st->ddy = dy6 + (2.0f * cy);

    st->dz = dz + cz + ((hz0 + (az2 * 0.5f)) * inv_n);
    st->dddz = dz6;
    st->ddz = dz6 + (2.0f * cz);
}

void Spline_StepCubicForwardDiff(void * state, void * out_pos) {
    RenderSplineState *st = Render_PtrAsSplineState(state);
    Vec3f *out = Render_PtrAsVec3f(out_pos);

    out->x = st->x;
    st->x += st->dx;
    st->dx += st->ddx;
    st->ddx += st->dddx;

    out->y = st->y;
    st->y += st->dy;
    st->dy += st->ddy;
    st->ddy += st->dddy;

    out->z = st->z;
    st->z += st->dz;
    st->dz += st->ddz;
    st->ddz += st->dddz;

    st->step_count--;
}
