/* Modular unit render/quat_math: Quat_Multiply, Quat_FromFixedEuler, Quat_FromFixedEulerExact and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Quat_Multiply(void * lhs_quat, void * rhs_quat, void * out_quat) {
    RenderQuat *q0 = Render_PtrAsQuat(lhs_quat);
    RenderQuat *q1 = Render_PtrAsQuat(rhs_quat);
    RenderQuat *out = Render_PtrAsQuat(out_quat);
    f32 w0 = q0->w;
    f32 x1 = q1->x;
    f32 x0 = q0->x;
    f32 w1 = q1->w;
    f32 y0 = q0->y;
    f32 z1 = q1->z;
    f32 y1 = q1->y;
    f32 z0 = q0->z;
    f32 y0_w1 = y0 * w1;

    out->x = ((w0 * x1) + (x0 * w1) + (y0 * z1)) - (z0 * y1);
    out->w = (((w0 * w1) - (x0 * x1)) - (y0 * y1)) - (z0 * z1);
    out->z = ((w0 * z1) + (z0 * w1) + (x0 * y1)) - (y0 * x1);
    out->y = ((w0 * y1) + y0_w1 + (z0 * x1)) - (x0 * z1);
}

void Quat_FromFixedEuler(void * euler_fixed, void * out_quat) {
    Vec3f *euler = Render_PtrAsVec3f(euler_fixed);
    RenderQuat *out = Render_PtrAsQuat(out_quat);
    const f32 *sin_tbl = Render_GetSinTable();
    s32 ix = (s32)(euler->x * 0.0007669904f * 651.8986f);
    f32 sx = sin_tbl[ix & 0xFFF];
    s32 iz = (s32)(euler->z * 0.0007669904f * 651.8986f);
    f32 sz = sin_tbl[iz & 0xFFF];
    f32 sx_sz = sx * sz;
    f32 cz = sin_tbl[(iz - 0x400) & 0xFFF];
    f32 sx_cz = sx * cz;
    f32 cx = sin_tbl[(ix - 0x400) & 0xFFF];
    f32 cx_sz = cx * sz;
    f32 cx_cz = cx * cz;
    s32 iy = (s32)(euler->y * 0.0007669904f * 651.8986f);
    f32 sy = sin_tbl[iy & 0xFFF];
    f32 cy = sin_tbl[(iy - 0x400) & 0xFFF];

    out->x = (sy * cx_sz) - (cy * sx_cz);
    out->y = (sy * cx_cz) + (cy * sx_sz);
    out->z = (sy * sx_cz) - (cy * cx_sz);
    out->w = (sy * sx_sz) + (cy * cx_cz);
}

void Quat_FromFixedEulerExact(void * euler_fixed, void * out_quat) {
    Vec3f *euler = Render_PtrAsVec3f(euler_fixed);
    RenderQuat *out = Render_PtrAsQuat(out_quat);
    f32 half_x = euler->x * 0.0007669904f;
    f32 half_y = euler->y * 0.0007669904f;
    f32 half_z = euler->z * 0.0007669904f;
    f32 cx = cosf(half_x);
    f32 sx = sinf(half_x);
    f32 cy = cosf(half_y);
    f32 sy = sinf(half_y);
    f32 cz = cosf(half_z);
    f32 sz = sinf(half_z);
    f32 cx_cz = cx * cz;
    f32 cx_sz = cx * sz;
    f32 sx_cz = sx * cz;
    f32 sx_sz = sx * sz;

    out->x = (cy * sx_cz) - (sy * cx_sz);
    out->y = (cy * sx_sz) + (sy * cx_cz);
    out->z = (cy * cx_sz) - (sy * sx_cz);
    out->w = (cy * cx_cz) + (sy * sx_sz);
}

void Quat_ToMatrix3x3(void * quat, void * out_mtx) {
    RenderQuat *q = Render_PtrAsQuat(quat);
    RenderMatrix3x3f *mtx = Render_PtrAsMatrix3x3f(out_mtx);
    f32 y = q->y;
    f32 y2 = 2.0f * y;
    f32 x = q->x;
    f32 z = q->z;
    f32 xy2 = y2 * x;
    f32 z2 = 2.0f * z;
    f32 xz2 = z2 * x;
    f32 yy2 = y2 * y;
    f32 zz2 = z2 * z;
    f32 w = q->w;
    f32 yw2 = y2 * w;
    f32 zw2 = z2 * w;
    f32 x2 = 2.0f * x;
    f32 xx2 = x2 * x;
    f32 yz2 = z2 * y;
    f32 xw2 = x2 * w;

    mtx->m[0][1] = xy2 - zw2;
    mtx->m[0][2] = xz2 + yw2;
    mtx->m[1][0] = xy2 + zw2;
    mtx->m[1][2] = yz2 - xw2;
    mtx->m[2][0] = xz2 - yw2;
    mtx->m[2][1] = yz2 + xw2;
    mtx->m[0][0] = 1.0f - (yy2 + zz2);
    mtx->m[1][1] = 1.0f - (xx2 + zz2);
    mtx->m[2][2] = 1.0f - (xx2 + yy2);
}

void Quat_Nlerp(f32 t, void * quat_a, void * quat_b, void * out_quat) {
    RenderQuat *qa = Render_PtrAsQuat(quat_a);
    RenderQuat *qb = Render_PtrAsQuat(quat_b);
    RenderQuat *out = Render_PtrAsQuat(out_quat);
    const f32 *sin_tbl = Render_GetSinTable();
    f32 dot = (qa->x * qb->x) + (qa->y * qb->y) + (qa->z * qb->z) + (qa->w * qb->w);
    s32 flip = 0;
    f32 weight_b = t;
    f32 weight_a;

    if (dot < 0.0f) {
        flip = 1;
        dot = -dot;
    }

    if ((1.0f - dot) > 0.01f) {
        f32 d2 = dot * dot;
        f32 d3 = d2 * dot;
        f32 theta = ((1.5708f - (dot * 1.01744f)) - (d3 * 0.0207019f)) - (d2 * d3 * 0.32649f);
        f32 inv_sin = 1.0f / sin_tbl[((s32)(theta * 651.8986f) - 0x400) & 0xFFF];
        f32 t_theta = theta * weight_b;
        f32 rem_scaled = (theta - t_theta) * 651.8986f;
        weight_b = sin_tbl[((s32)(t_theta * 651.8986f) - 0x400) & 0xFFF] * inv_sin;
        weight_a = sin_tbl[((s32)rem_scaled - 0x400) & 0xFFF] * inv_sin;
    } else {
        weight_a = 1.0f - weight_b;
    }

    if (flip != 0) {
        weight_a = -weight_a;
    }

    out->x = (weight_a * qa->x) + (weight_b * qb->x);
    out->y = (weight_a * qa->y) + (weight_b * qb->y);
    out->z = (weight_a * qa->z) + (weight_b * qb->z);
    out->w = (weight_a * qa->w) + (weight_b * qb->w);
}

void Quat_Slerp(f32 t, void * quat_a, void * quat_b, void * out_quat) {
    RenderQuat *qa = Render_PtrAsQuat(quat_a);
    RenderQuat *qb = Render_PtrAsQuat(quat_b);
    RenderQuat *out = Render_PtrAsQuat(out_quat);
    f32 dot = (qa->x * qb->x) + (qa->y * qb->y) + (qa->z * qb->z) + (qa->w * qb->w);
    s32 flip = 0;
    f32 weight_b = t;
    f32 weight_a;

    if (dot < 0.0f) {
        flip = 1;
        dot = -dot;
    }

    if ((1.0f - dot) > 0.01f) {
        f32 d2 = dot * dot;
        f32 d3 = d2 * dot;
        f32 theta = ((1.5708f - (dot * 1.01744f)) - (d3 * 0.0207019f)) - (d2 * d3 * 0.32649f);
        f32 inv_sin = 1.0f / sinf(theta);
        f32 t_theta = theta * weight_b;
        weight_b = sinf(t_theta) * inv_sin;
        weight_a = sinf(theta - t_theta) * inv_sin;
    } else {
        weight_a = 1.0f - weight_b;
    }

    if (flip != 0) {
        weight_a = -weight_a;
    }

    out->x = (weight_a * qa->x) + (weight_b * qb->x);
    out->y = (weight_a * qa->y) + (weight_b * qb->y);
    out->z = (weight_a * qa->z) + (weight_b * qb->z);
    out->w = (weight_a * qa->w) + (weight_b * qb->w);
}
