/* Modular unit render/vec3_math: Vec3_RotateAndScale, Vec3_Zero, Vec3_Copy and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Vec3_RotateAndScale(void * euler_rad, void * in_vec, void * out_vec, f32 scale) {
    Vec3f *euler = Render_PtrAsVec3f(euler_rad);
    RenderMatrix3x3f *mtx_in = Render_PtrAsMatrix3x3f(in_vec);
    RenderMatrix3x3f *mtx_out = Render_PtrAsMatrix3x3f(out_vec);
    Vec3s angles_s16;

    angles_s16.x = (s16)(s32)(euler->x * 651.8986f);
    angles_s16.y = (s16)(s32)(euler->y * 651.8986f);
    angles_s16.z = (s16)(s32)(euler->z * 651.8986f);
    Math_Matrix3x3FromEulerYXZ(&angles_s16, mtx_in);
    mtx_out->m[0][0] = mtx_in->m[0][0] * scale;
    mtx_out->m[0][1] = mtx_in->m[0][1] * scale;
    mtx_out->m[0][2] = mtx_in->m[0][2] * scale;
    mtx_out->m[1][0] = mtx_in->m[1][0] * scale;
    mtx_out->m[1][1] = mtx_in->m[1][1] * scale;
    mtx_out->m[1][2] = mtx_in->m[1][2] * scale;
    mtx_out->m[2][0] = mtx_in->m[2][0];
    mtx_out->m[2][1] = mtx_in->m[2][1];
    mtx_out->m[2][2] = mtx_in->m[2][2];
}

void Vec3_Zero(void * vec) {
    Vec3f *v = Render_PtrAsVec3f(vec);
    v->z = 0.0f;
    v->y = 0.0f;
    v->x = 0.0f;
}

void Vec3_Copy(void * src_vec, void * dst_vec) {
    Vec3f *src = Render_PtrAsVec3f(src_vec);
    Vec3f *dst = Render_PtrAsVec3f(dst_vec);
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

void Vec3_Add(void * lhs_vec, void * rhs_vec, void * out_vec) {
    Vec3f *lhs = Render_PtrAsVec3f(lhs_vec);
    Vec3f *rhs = Render_PtrAsVec3f(rhs_vec);
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    out->x = lhs->x + rhs->x;
    out->y = lhs->y + rhs->y;
    out->z = lhs->z + rhs->z;
}

void Vec3_Sub(void * lhs_vec, void * rhs_vec, void * out_vec) {
    Vec3f *lhs = Render_PtrAsVec3f(lhs_vec);
    Vec3f *rhs = Render_PtrAsVec3f(rhs_vec);
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    out->x = lhs->x - rhs->x;
    out->y = lhs->y - rhs->y;
    out->z = lhs->z - rhs->z;
}

void Vec3_SubDuplicate(void * lhs_vec, void * rhs_vec, void * out_vec) {
    Vec3f *lhs = Render_PtrAsVec3f(lhs_vec);
    Vec3f *rhs = Render_PtrAsVec3f(rhs_vec);
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    out->x = lhs->x - rhs->x;
    out->y = lhs->y - rhs->y;
    out->z = lhs->z - rhs->z;
}

void Vec3_TriangleCentroid(void * vtx_a, void * vtx_b, void * vtx_c, void * out_centroid) {
    Vec3f *a = Render_PtrAsVec3f(vtx_a);
    Vec3f *b = Render_PtrAsVec3f(vtx_b);
    Vec3f *c = Render_PtrAsVec3f(vtx_c);
    Vec3f *out = Render_PtrAsVec3f(out_centroid);
    out->x = (a->x + b->x + c->x) * 0.33333334f;
    out->y = (a->y + b->y + c->y) * 0.33333334f;
    out->z = (a->z + b->z + c->z) * 0.33333334f;
}

f32 Vec3_Distance(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return Math_SqrtfSafe((dx * dx) + (dy * dy) + (dz * dz));
}

f32 Vec3_DistanceXZ(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    f32 dx = a->x - b->x;
    f32 dz = a->z - b->z;
    return Math_SqrtfSafe((dx * dx) + (dz * dz));
}

f32 Vec3_PointToSegmentDistanceSq(void * point, void * seg_a, void * seg_b, void * out_closest) {
    Vec3f *closest_dst = Render_PtrAsVec3f(point);
    Vec3f *a = Render_PtrAsVec3f(seg_a);
    Vec3f *b = Render_PtrAsVec3f(seg_b);
    Vec3f *query_pt = Render_PtrAsVec3f(out_closest);
    f32 ax = a->x;
    f32 bx = b->x;
    f32 ay = a->y;
    f32 dx = ax - bx;
    f32 by = b->y;
    f32 az = a->z;
    f32 dy = ay - by;
    f32 bz = b->z;
    f32 dz = az - bz;
    f32 len_sq = (dx * dx) + (dy * dy) + (dz * dz);
    f32 qx = query_pt->x;
    f32 t;

    if (len_sq == 0.0f) {
        closest_dst->x = ax;
        closest_dst->y = ay;
        closest_dst->z = az;
        return 0.0f;
    }

    t = ((((ax * ax) + (bx * qx)) - (ax * (bx + qx))) + (dy * (ay - query_pt->y)) + (dz * (az - query_pt->z))) / len_sq;
    if (t < 0.0f) {
        t = 0.0f;
        closest_dst->x = ax;
        closest_dst->y = ay;
        closest_dst->z = az;
    } else if (t <= 1.0f) {
        closest_dst->x = ax + (t * (bx - ax));
        closest_dst->y = ay + (t * (by - ay));
        closest_dst->z = az + (t * (bz - az));
    } else {
        t = 1.0f;
        closest_dst->x = bx;
        closest_dst->y = by;
        closest_dst->z = bz;
    }
    return t;
}

f32 Vec3_Length(void * vec) {
    Vec3f *v = Render_PtrAsVec3f(vec);
    return Math_SqrtfSafe((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
}

f32 Vec3_Normalize(void * out_vec, void * in_vec) {
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    Vec3f *in = Render_PtrAsVec3f(in_vec);
    f32 x = in->x;
    f32 y = in->y;
    f32 z = in->z;
    f32 len = Math_SqrtfSafe((x * x) + (y * y) + (z * z));

    if (out != NULL) {
        if (len != 0.0f) {
            f32 inv_len = 1.0f / len;
            out->x = x * inv_len;
            out->y = y * inv_len;
            out->z = z * inv_len;
        } else {
            out->z = 0.0f;
            out->y = 0.0f;
            out->x = 0.0f;
        }
    }
    return len;
}

f32 Vec3_NormalizeApprox(void * out_vec, void * in_vec) {
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    Vec3f *in = Render_PtrAsVec3f(in_vec);
    f32 len = Vec3_LengthApprox(in->x, in->y, in->z);

    if (len == 0.0f) {
        out->z = 0.0f;
        out->y = 0.0f;
        out->x = 0.0f;
    } else {
        f32 inv_len = 1.0f / len;
        out->x = in->x * inv_len;
        out->y = in->y * inv_len;
        out->z = in->z * inv_len;
    }
    return len;
}

s32 Vec3_ComputeTriangleNormal(void * out_normal, void * vtx_a, void * vtx_b, void * vtx_c) {
    RenderPlane4f *plane = Render_PtrAsPlane(out_normal);
    Vec3f *a = Render_PtrAsVec3f(vtx_a);
    Vec3f *b = Render_PtrAsVec3f(vtx_b);
    Vec3f *c = Render_PtrAsVec3f(vtx_c);
    f32 ax = a->x;
    f32 ay = a->y;
    f32 az = a->z;
    f32 bx = b->x;
    f32 by = b->y;
    f32 bz = b->z;
    f32 abx = bx - ax;
    f32 aby = by - ay;
    f32 abz = bz - az;
    f32 bcx = c->x - bx;
    f32 bcy = c->y - by;
    f32 bcz = c->z - bz;
    f32 nx = (aby * bcz) - (abz * bcy);
    f32 ny = (abz * bcx) - (abx * bcz);
    f32 nz = (abx * bcy) - (aby * bcx);
    f32 len = Math_SqrtfSafe((nx * nx) + (ny * ny) + (nz * nz));

    if (len == 0.0f) {
        plane->ny = 0.0f;
        plane->nx = 0.0f;
        plane->nz = 0.0f;
        plane->d = (-plane->nx * ax) - (plane->ny * ay);
        return 0;
    }

    {
        f32 inv_len = 1.0f / len;
        plane->nx = nx * inv_len;
        plane->ny = ny * inv_len;
        plane->nz = nz * inv_len;
        plane->d = ((-plane->nx * ax) - (plane->ny * ay)) - (plane->nz * az);
    }
    return 1;
}

s32 Vec3_GetDominantAxis(void * vec) {
    Vec3f *v = Render_PtrAsVec3f(vec);
    f32 abs_x = Math_Fabsf(v->x);
    f32 abs_y = Math_Fabsf(v->y);
    f32 abs_z = Math_Fabsf(v->z);

    if ((abs_y < abs_x) && (abs_z < abs_x)) {
        return 0;
    }
    if ((abs_x < abs_y) && (abs_z < abs_y)) {
        return 1;
    }
    if ((abs_x < abs_z) && (abs_y < abs_z)) {
        return 2;
    }
    return 3;
}

void Vec3_AddRandomJitter(void * vec, f32 range, f32 bias) {
    Vec3f *v = Render_PtrAsVec3f(vec);
    v->x += Random_FloatSigned(range, bias);
    v->y += Random_FloatSigned(range, bias);
    v->z += Random_FloatSigned(range, bias);
}

f32 Vec3_DistanceApprox(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    f32 dx = Math_Fabsf(a->x - b->x);
    f32 dy = Math_Fabsf(a->y - b->y);
    f32 dz = Math_Fabsf(a->z - b->z);
    f32 swap;

    if (dx < dy) {
        swap = dx;
        dx = dy;
        dy = swap;
    }
    if (dx < dz) {
        swap = dz;
        dz = dx;
        dx = swap;
    }
    if (dy < dz) {
        swap = dy;
        dy = dz;
        dz = swap;
    }
    return (dx * 0.9398f) + (dy * 0.3893f) + (dz * 0.2987f);
}

f32 Vec3_DistanceApproxAlt(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    f32 dx = Math_Fabsf(a->x - b->x);
    f32 dy = Math_Fabsf(a->y - b->y);
    f32 dz = Math_Fabsf(a->z - b->z);
    f32 swap;

    if (dx < dy) {
        swap = dx;
        dx = dy;
        dy = swap;
    }
    if (dx < dz) {
        swap = dz;
        dz = dx;
        dx = swap;
    }
    if (dy < dz) {
        swap = dy;
        dy = dz;
        dz = swap;
    }
    return (dx * 0.9398f) + (dy * 0.3893f) + (dz * 0.2987f);
}

f32 Vec3_LengthApprox(f32 x, f32 y, f32 z) {
    f32 ax = Math_Fabsf(x);
    f32 ay = Math_Fabsf(y);
    f32 az = Math_Fabsf(z);
    f32 swap;

    if (ax < ay) {
        swap = ax;
        ax = ay;
        ay = swap;
    }
    if (ax < az) {
        swap = az;
        az = ax;
        ax = swap;
    }
    if (ay < az) {
        swap = ay;
        ay = az;
        az = swap;
    }
    return (ax * 0.9398f) + (ay * 0.3893f) + (az * 0.2987f);
}

f32 Vec3_DistanceXZApprox(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    return Vec2_LengthApprox(a->x - b->x, a->z - b->z);
}

void Vec3_FromSphericalAngles(void * out_vec, f32 radius, f32 yaw, f32 pitch) {
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    const f32 *sin_tbl = Render_GetSinTable();
    s32 yaw_idx = (s32)(yaw * 651.8986f);
    s32 pitch_idx = (s32)(pitch * 651.8986f);
    f32 sin_pitch = sin_tbl[pitch_idx & 0xFFF];

    out->y = radius * sin_tbl[(pitch_idx - 0x400) & 0xFFF];
    out->x = radius * sin_tbl[(yaw_idx - 0x400) & 0xFFF] * sin_pitch;
    out->z = radius * sin_tbl[yaw_idx & 0xFFF] * sin_pitch;
}

void Vec3_ToPitchYawLength(void * out_angles, f32 x, f32 y, f32 z) {
    Vec3f *out = Render_PtrAsVec3f(out_angles);
    f32 xz_sq = (x * x) + (z * z);
    out->x = Math_Atan2Fast(y, Math_SqrtfSafe(xz_sq)) * 651.8986f;
    out->y = Math_Atan2Fast(x, z) * 651.8986f;
    out->z = Math_SqrtfSafe(xz_sq + (y * y));
}

void Vec3_ToPitchYawFast(void * out_angles, f32 x, f32 y, f32 z) {
    Vec3f *out = Render_PtrAsVec3f(out_angles);
    f32 yaw;
    out->x = Math_Atan2f(y, Math_SqrtfSafe((x * x) + (z * z))) * 651.8986f;
    yaw = Math_Atan2f(x, z) * 651.8986f;
    out->z = 0.0f;
    out->y = yaw;
}

void Vec3_ToPitchYawApprox(void * out_angles, f32 x, f32 y, f32 z) {
    Vec3f *out = Render_PtrAsVec3f(out_angles);
    f32 yaw;
    out->x = Math_Atan2Fast(y, Vec2_LengthApprox(x, z)) * 651.8986f;
    yaw = Math_Atan2Fast(x, z) * 651.8986f;
    out->z = 0.0f;
    out->y = yaw;
}

void Vec3_ToPitchYawRadians(void * out_angles, f32 x, f32 y, f32 z) {
    Vec3f *out = Render_PtrAsVec3f(out_angles);
    out->x = Math_Atan2Fast(y, Math_SqrtfSafe((x * x) + (z * z)));
    out->y = Math_Atan2Fast(x, z);
    out->z = 0.0f;
}

void Vec3_Cross(void * lhs_vec, void * rhs_vec, void * out_vec) {
    Vec3f *lhs = Render_PtrAsVec3f(lhs_vec);
    Vec3f *rhs = Render_PtrAsVec3f(rhs_vec);
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    f32 ay = lhs->y;
    f32 bz = rhs->z;
    f32 az = lhs->z;
    f32 by = rhs->y;
    f32 bx = rhs->x;
    f32 ax = lhs->x;

    out->x = (ay * bz) - (az * by);
    out->y = (az * bx) - (ax * bz);
    out->z = (ax * by) - (ay * bx);
}

f32 Vec3_DistanceSq(void * vec_a, void * vec_b) {
    Vec3f *a = Render_PtrAsVec3f(vec_a);
    Vec3f *b = Render_PtrAsVec3f(vec_b);
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;
    return (dx * dx) + (dy * dy) + (dz * dz);
}

void Vec3_CopyToTwo(void * src_vec, void * dst_a, void * dst_b) {
    Vec3f *src = Render_PtrAsVec3f(src_vec);
    Vec3f *a = Render_PtrAsVec3f(dst_a);
    Vec3f *b = Render_PtrAsVec3f(dst_b);
    f32 val;

    val = src->x;
    b->x = val;
    a->x = val;
    val = src->y;
    b->y = val;
    a->y = val;
    val = src->z;
    b->z = val;
    a->z = val;
}

void Vec3_Scale(void * in_vec, f32 scale, void * out_vec) {
    Vec3f *in = Render_PtrAsVec3f(in_vec);
    Vec3f *out = Render_PtrAsVec3f(out_vec);
    out->x = scale * in->x;
    out->y = scale * in->y;
    out->z = scale * in->z;
}
