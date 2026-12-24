/* Modular unit level/collision_tests_core: Collision_TestActorSphere, Collision_TestBoundingSpheres, Collision_TestSegmentAabb and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

static f32 Collision_ClosestPointOnTriangleSq(Vec3f * point, Vec3f * v0, Vec3f * v1, Vec3f * v2);

s32 Collision_TestActorSphere(void * actor, void * center, f32 radius) {
    WorldActor * act = actor;
    Vec3f * pt = center;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_sq;
    f32 rad_sum;

    if (act->prop_def == NULL) {
        return FALSE;
    }

    dx = pt->x - act->pos.x;
    dy = pt->y - act->pos.y;
    dz = pt->z - act->pos.z;
    rad_sum = act->radius + radius;
    dist_sq = (dx * dx) + (dy * dy) + (dz * dz);

    if ((rad_sum * rad_sum) <= dist_sq) {
        return FALSE;
    }
    return TRUE;
}

s32 Collision_TestBoundingSpheres(void * sphere_a, void * center_b, f32 radius_b) {
    CollisionSphere * sph_a = sphere_a;
    Vec3f * pt_b = center_b;
    f32 dx = pt_b->x - sph_a->center.x;
    f32 dy = pt_b->y - sph_a->center.y;
    f32 dz = pt_b->z - sph_a->center.z;
    f32 rad_sum = sph_a->radius + radius_b;
    f32 dist_sq = (dx * dx) + (dy * dy) + (dz * dz);

    if ((rad_sum * rad_sum) <= dist_sq) {
        return FALSE;
    }
    return TRUE;
}

s32 Collision_TestSegmentAabb(void * aabb, void * seg_start, void * seg_end) {
    CollisionAabb * box = aabb;
    Vec3f * p0 = seg_start;
    Vec3f * p1 = seg_end;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 t;
    f32 hit_y;
    f32 hit_z;
    f32 hit_x;

    if (box == NULL) {
        return FALSE;
    }

    if ((p0->x < box->min.x) && (p1->x < box->min.x)) {
        return FALSE;
    }
    if ((box->max.x < p0->x) && (box->max.x < p1->x)) {
        return FALSE;
    }
    if ((p0->z < box->min.z) && (p1->z < box->min.z)) {
        return FALSE;
    }
    if ((box->max.z < p0->z) && (box->max.z < p1->z)) {
        return FALSE;
    }
    if ((p0->y < box->min.y) && (p1->y < box->min.y)) {
        return FALSE;
    }
    if ((box->max.y < p0->y) && (box->max.y < p1->y)) {
        return FALSE;
    }

    dx = p1->x - p0->x;
    dy = p1->y - p0->y;
    dz = p1->z - p0->z;

    if (dx != 0.0f) {
        if (p0->x <= box->min.x) {
            t = (box->min.x - p0->x) / dx;
            hit_z = p0->z + (dz * t);
            hit_y = p0->y + (dy * t);
            if ((box->min.z < hit_z) && (hit_z < box->max.z) && (box->min.y < hit_y) && (hit_y < box->max.y)) {
                return TRUE;
            }
        } else if (box->max.x <= p0->x) {
            t = (box->max.x - p0->x) / dx;
            hit_z = p0->z + (dz * t);
            hit_y = p0->y + (dy * t);
            if ((box->min.z < hit_z) && (hit_z < box->max.z) && (box->min.y < hit_y) && (hit_y < box->max.y)) {
                return TRUE;
            }
        }
    }

    if (dz != 0.0f) {
        if (p0->z <= box->min.z) {
            t = (box->min.z - p0->z) / dz;
            hit_x = p0->x + (dx * t);
            hit_y = p0->y + (dy * t);
            if ((box->min.x < hit_x) && (hit_x < box->max.x) && (box->min.y < hit_y) && (hit_y < box->max.y)) {
                return TRUE;
            }
        } else if (box->max.z <= p0->z) {
            t = (box->max.z - p0->z) / dz;
            hit_x = p0->x + (dx * t);
            hit_y = p0->y + (dy * t);
            if ((box->min.x < hit_x) && (hit_x < box->max.x) && (box->min.y < hit_y) && (hit_y < box->max.y)) {
                return TRUE;
            }
        }
    }

    if (dy != 0.0f) {
        if (p0->y <= box->min.y) {
            t = (box->min.y - p0->y) / dy;
            hit_x = p0->x + (dx * t);
            hit_z = p0->z + (dz * t);
            if ((box->min.x < hit_x) && (hit_x < box->max.x) && (box->min.z < hit_z) && (hit_z < box->max.z)) {
                return TRUE;
            }
        } else if (box->max.y <= p0->y) {
            t = (box->max.y - p0->y) / dy;
            hit_x = p0->x + (dx * t);
            hit_z = p0->z + (dz * t);
            if ((box->min.x < hit_x) && (hit_x < box->max.x) && (box->min.z < hit_z) && (hit_z < box->max.z)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

s32 Collision_TestSegmentAabbExpanded(void * aabb, f32 * seg_start, f32 * seg_end, f32 margin) {
    CollisionAabb * box = aabb;
    f32 min_x = box->min.x - margin;
    f32 min_y = box->min.y - margin;
    f32 min_z = box->min.z - margin;
    f32 max_x = box->max.x + margin;
    f32 max_y = box->max.y + margin;
    f32 max_z = box->max.z + margin;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 t;
    f32 hit_y;
    f32 hit_z;
    f32 hit_x;

    if (box == NULL) {
        return FALSE;
    }

    if ((seg_start[0] < min_x) && (seg_end[0] < min_x)) {
        return FALSE;
    }
    if ((max_x < seg_start[0]) && (max_x < seg_end[0])) {
        return FALSE;
    }
    if ((seg_start[2] < min_z) && (seg_end[2] < min_z)) {
        return FALSE;
    }
    if ((max_z < seg_start[2]) && (max_z < seg_end[2])) {
        return FALSE;
    }
    if ((seg_start[1] < min_y) && (seg_end[1] < min_y)) {
        return FALSE;
    }
    if ((max_y < seg_start[1]) && (max_y < seg_end[1])) {
        return FALSE;
    }

    dx = seg_end[0] - seg_start[0];
    dy = seg_end[1] - seg_start[1];
    dz = seg_end[2] - seg_start[2];

    if (dx != 0.0f) {
        if (seg_start[0] <= min_x) {
            t = (min_x - seg_start[0]) / dx;
            hit_z = seg_start[2] + (dz * t);
            hit_y = seg_start[1] + (dy * t);
            if ((min_z < hit_z) && (hit_z < max_z) && (min_y < hit_y) && (hit_y < max_y)) {
                return TRUE;
            }
        } else if (max_x <= seg_start[0]) {
            t = (max_x - seg_start[0]) / dx;
            hit_z = seg_start[2] + (dz * t);
            hit_y = seg_start[1] + (dy * t);
            if ((min_z < hit_z) && (hit_z < max_z) && (min_y < hit_y) && (hit_y < max_y)) {
                return TRUE;
            }
        }
    }

    if (dz != 0.0f) {
        if (seg_start[2] <= min_z) {
            t = (min_z - seg_start[2]) / dz;
            hit_x = seg_start[0] + (dx * t);
            hit_y = seg_start[1] + (dy * t);
            if ((min_x < hit_x) && (hit_x < max_x) && (min_y < hit_y) && (hit_y < max_y)) {
                return TRUE;
            }
        } else if (max_z <= seg_start[2]) {
            t = (max_z - seg_start[2]) / dz;
            hit_x = seg_start[0] + (dx * t);
            hit_y = seg_start[1] + (dy * t);
            if ((min_x < hit_x) && (hit_x < max_x) && (min_y < hit_y) && (hit_y < max_y)) {
                return TRUE;
            }
        }
    }

    if (dy != 0.0f) {
        if (seg_start[1] <= min_y) {
            t = (min_y - seg_start[1]) / dy;
            hit_x = seg_start[0] + (dx * t);
            hit_z = seg_start[2] + (dz * t);
            if ((min_x < hit_x) && (hit_x < max_x) && (min_z < hit_z) && (hit_z < max_z)) {
                return TRUE;
            }
        } else if (max_y <= seg_start[1]) {
            t = (max_y - seg_start[1]) / dy;
            hit_x = seg_start[0] + (dx * t);
            hit_z = seg_start[2] + (dz * t);
            if ((min_x < hit_x) && (hit_x < max_x) && (min_z < hit_z) && (hit_z < max_z)) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

s32 Collision_TestSegmentBounds2D(void * bounds, f32 * seg_start, s16 * seg_end) {
    CollisionAxisBounds * box = bounds;
    void * end_raw = seg_end;
    Vec3f * end_vec = end_raw;
    f32 eps = 0.04f;

    if (box == NULL) {
        return FALSE;
    }

    if ((seg_start[0] < (box->min_x - eps)) && (end_vec->x < (box->min_x - eps))) {
        return FALSE;
    }
    if (((box->max_x + eps) < seg_start[0]) && ((box->max_x + eps) < end_vec->x)) {
        return FALSE;
    }
    if ((seg_start[2] < (box->min_z - eps)) && (end_vec->z < (box->min_z - eps))) {
        return FALSE;
    }
    if (((box->max_z + eps) < seg_start[2]) && ((box->max_z + eps) < end_vec->z)) {
        return FALSE;
    }
    if ((seg_start[1] < box->min_y) && (end_vec->y < box->min_y)) {
        return FALSE;
    }
    if ((box->max_y < seg_start[1]) && (box->max_y < end_vec->y)) {
        return FALSE;
    }
    return TRUE;
}

s32 Collision_IntersectRayTriangle(f32 * ray_origin, f32 * ray_end, void * vtx_a, void * vtx_b, void * vtx_c, f32 * out_hit_pos) {
    Vec3f * va = vtx_a;
    Vec3f * vb = vtx_b;
    Vec3f * vc = vtx_c;
    Vec3f edge1;
    Vec3f edge2;
    Vec3f tvec;
    Vec3f qvec;
    f32 dir_y;
    f32 pvec_x;
    f32 pvec_z;
    f32 det;
    f32 u_unscaled;
    f32 v_unscaled;
    f32 inv_det;

    edge1.x = vb->x - va->x;
    edge1.y = vb->y - va->y;
    edge1.z = vb->z - va->z;

    edge2.x = vc->x - va->x;
    edge2.y = vc->y - va->y;
    edge2.z = vc->z - va->z;

    dir_y = ray_end[1];
    pvec_x = dir_y * edge2.z;
    pvec_z = -(dir_y * edge2.x);

    det = (edge1.x * pvec_x) + (edge1.z * pvec_z);
    if (det < 1e-10f) {
        return FALSE;
    }

    tvec.x = ray_origin[0] - va->x;
    tvec.y = ray_origin[1] - va->y;
    tvec.z = ray_origin[2] - va->z;

    u_unscaled = (tvec.x * pvec_x) + (tvec.z * pvec_z);
    if (((f64)u_unscaled < 0.0) || (det < u_unscaled)) {
        return FALSE;
    }

    qvec.x = (tvec.y * edge1.z) - (tvec.z * edge1.y);
    qvec.y = (tvec.z * edge1.x) - (tvec.x * edge1.z);
    qvec.z = (tvec.x * edge1.y) - (tvec.y * edge1.x);

    v_unscaled = dir_y * qvec.y;
    if (((f64)v_unscaled < 0.0) || (det < (u_unscaled + v_unscaled))) {
        return FALSE;
    }

    inv_det = (f32)(1.0 / (f64)det);
    *out_hit_pos = ((edge2.x * qvec.x) + (edge2.y * qvec.y) + (edge2.z * qvec.z)) * inv_det;
    return TRUE;
}

void Collision_GetPropTriVertices(RoomStaticPropDef * def, s32 tri_idx, Vec3f ** out_v0, Vec3f ** out_v1, Vec3f ** out_v2) {
    Vec3f * verts = def->vertices;

    if ((def->mesh_flags & 0x4U) != 0U) {
        u16 * idx16 = def->indices;
        s32 base = tri_idx * 3;
        *out_v0 = &verts[idx16[base]];
        *out_v1 = &verts[idx16[base + 1]];
        *out_v2 = &verts[idx16[base + 2]];
    } else {
        u8 * idx8 = def->indices;
        s32 base = tri_idx * 3;
        *out_v0 = &verts[idx8[base]];
        *out_v1 = &verts[idx8[base + 1]];
        *out_v2 = &verts[idx8[base + 2]];
    }
}

static f32 Collision_ClosestPointOnTriangleSq(Vec3f * point, Vec3f * v0, Vec3f * v1, Vec3f * v2) {
    Vec3f closest_a;
    Vec3f closest_b;
    Vec3f closest_c;
    f32 d0;
    f32 d1;
    f32 d2;
    f32 min_d;

    Vec3_PointToSegmentDistanceSq(&closest_a, v0, v1, point);
    d0 = Vec3_DistanceSq(&closest_a, point);

    Vec3_PointToSegmentDistanceSq(&closest_b, v1, v2, point);
    d1 = Vec3_DistanceSq(&closest_b, point);

    Vec3_PointToSegmentDistanceSq(&closest_c, v2, v0, point);
    d2 = Vec3_DistanceSq(&closest_c, point);

    min_d = d0;
    if ((d1 < min_d) && (d1 < d2)) {
        min_d = d1;
    } else if ((d2 < min_d) && (d2 < d1)) {
        min_d = d2;
    }
    return min_d;
}

void Collision_ApplyPropConveyorDelta(PortalStaticProp * prop, Vec3f * out_delta) {
    if (prop == NULL) {
        return;
    }

    if ((prop->flags & 0x02000000U) != 0U) {
        out_delta->x -= 0.1f;
        out_delta->y -= 0.05f;
    }
    if ((prop->flags & 0x04000000U) != 0U) {
        out_delta->x += 0.1f;
        out_delta->y -= 0.05f;
    }
    if ((prop->flags & 0x08000000U) != 0U) {
        out_delta->z -= 0.1f;
        out_delta->y -= 0.05f;
    }
    if ((prop->flags & 0x10000000U) != 0U) {
        out_delta->z += 0.1f;
        out_delta->y -= 0.05f;
    }
}

void Collision_ComputeActorCarryDelta(WorldActor * actor, Vec3f * local_hit_offset, Vec3f * out_carry_delta, Vec3f * out_rot_delta) {
    Vec3s cur_rot_s16;
    Vec3s next_rot_s16;
    Matrix3x3 cur_mtx;
    Matrix3x3 next_mtx;
    Vec3f world_pt_cur;
    Vec3f world_pt_next;
    Vec3f rot_delta;

    rot_delta.x = actor->rot.x - actor->vel.x;
    rot_delta.y = actor->rot.y - actor->vel.y;
    rot_delta.z = actor->rot.z - actor->vel.z;

    if (out_carry_delta != NULL) {
        cur_rot_s16.x = (s16)actor->rot.x;
        cur_rot_s16.y = (s16)actor->rot.y;
        cur_rot_s16.z = (s16)actor->rot.z;
        Math_Matrix3x3FromEulerZYX(&cur_rot_s16, &cur_mtx);
        Math_Matrix3x3TransformVec3(&cur_mtx, local_hit_offset, &world_pt_cur);

        next_rot_s16.x = (s16)(actor->rot.x + rot_delta.x);
        next_rot_s16.y = (s16)(actor->rot.y + rot_delta.y);
        next_rot_s16.z = (s16)(actor->rot.z + rot_delta.z);
        Math_Matrix3x3FromEulerZYX(&next_rot_s16, &next_mtx);
        Math_Matrix3x3TransformVec3(&next_mtx, local_hit_offset, &world_pt_next);

        out_carry_delta->x = (actor->pos.x - actor->prev_pos.x) + (world_pt_next.x - world_pt_cur.x);
        out_carry_delta->y = (actor->pos.y - actor->prev_pos.y) + (world_pt_next.y - world_pt_cur.y);
        out_carry_delta->z = (actor->pos.z - actor->prev_pos.z) + (world_pt_next.z - world_pt_cur.z);
    }

    if (out_rot_delta != NULL) {
        *out_rot_delta = rot_delta;
    }
}

s32 Collision_TestActorVerticalTris(
    WorldActor * actor,
    f32 * start_pos,
    Vec3f * ray_end,
    f32 dir_y_sign,
    f32 * best_dist,
    Vec3f * out_local_hit_offset
) {
    RoomStaticPropDef * def = actor->prop_def;
    Vec3s inv_rot;
    Matrix3x3 inv_mtx;
    Vec3f local_start;
    Vec3f local_end;
    Vec3f local_dir;
    Vec3f * v0;
    Vec3f * v1;
    Vec3f * v2;
    s32 grid_mask;
    s32 x_mask;
    s32 z_mask;
    s32 i;
    s32 hit_tri = -1;
    f32 t;

    inv_rot.x = (s16)(-actor->rot.x);
    inv_rot.y = (s16)(-actor->rot.y);
    inv_rot.z = (s16)(-actor->rot.z);
    Math_Matrix3x3FromEulerYXZ(&inv_rot, &inv_mtx);

    local_start.x = start_pos[0] - actor->pos.x;
    local_start.y = start_pos[1] - actor->pos.y;
    local_start.z = start_pos[2] - actor->pos.z;

    local_end.x = ray_end->x - actor->pos.x;
    local_end.y = ray_end->y - actor->pos.y;
    local_end.z = ray_end->z - actor->pos.z;

    Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_start);
    Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_end);

    if (!Collision_TestSegmentAabb(&def->bounds, &local_start, &local_end)) {
        return FALSE;
    }

    grid_mask = Collision_TestCellGridOverlap(&def->bounds, &local_start.x, &local_end.x);
    z_mask = grid_mask & 0xFF;
    x_mask = grid_mask & 0xFF00;

    local_dir.x = 0.0f;
    local_dir.y = dir_y_sign;
    local_dir.z = 0.0f;
    Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_dir);

    for (i = 0; i < def->tri_count; i++) {
        u16 tri_mask = def->tri_cell_masks[i];
        if (((tri_mask & z_mask) == 0) || ((tri_mask & x_mask) == 0)) {
            continue;
        }
        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
        if (Collision_IntersectSegmentTriangle(&local_start.x, &local_dir.x, v0, v1, v2, &t)) {
            if ((0.0f <= t) && (t < *best_dist)) {
                *best_dist = t;
                hit_tri = i;
            }
        }
    }

    if (hit_tri == -1) {
        return FALSE;
    }

    if (out_local_hit_offset != NULL) {
        out_local_hit_offset->x = start_pos[0] - actor->pos.x;
        out_local_hit_offset->y = (start_pos[1] - actor->pos.y) + (dir_y_sign * (*best_dist));
        out_local_hit_offset->z = start_pos[2] - actor->pos.z;
    }
    return TRUE;
}

s32 Collision_RaycastWorldAndActors(
    void * start_room,
    f32 * start_pos,
    void * end_pos,
    void * out_hit_pos,
    f32 radius,
    void * out_normal,
    void * ignore_actor,
    void * filter_flags
) {
    WorldRoom * cur_room = start_room;
    Vec3f * out_floor_pos = end_pos;
    Vec3f * out_water_pos = out_hit_pos;
    Vec3f * out_carry_delta = out_normal;
    Vec3f * out_rot_delta = ignore_actor;
    Plane4f * out_plane = filter_flags;
    Vec3f local_hit_offset;
    Vec3f ray_end;
    Vec3f step_start;
    Vec3f step_hit_pos;
    f32 best_dist = radius;
    f32 t;

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionHitProp(NULL);
    Level_SetCollisionFloorProp(NULL);

    if (cur_room == NULL) {
        return FALSE;
    }

    local_hit_offset.x = 0.0f;
    local_hit_offset.y = 0.0f;
    local_hit_offset.z = 0.0f;

    step_start.x = start_pos[0];
    step_start.y = start_pos[1];
    step_start.z = start_pos[2];

    ray_end.x = start_pos[0];
    ray_end.y = start_pos[1] - best_dist;
    ray_end.z = start_pos[2];

    while (cur_room != NULL) {
        RoomNeighborNode * neighbor = (cur_room->mesh_hdr != NULL) ? cur_room->mesh_hdr->neighbor_rooms : NULL;
        WorldActor * actor_list = cur_room->actors_head;
        PortalStaticProp * prop;

        while (actor_list != NULL) {
            WorldActor * actor = actor_list;
            while (actor != NULL) {
                if ((actor->prop_def != NULL) &&
                    ((actor->flags_58 & 0x400U) == 0U) &&
                    ((actor->flags_5C & 0x200U) != 0U) &&
                    Collision_TestActorSphere(actor, start_pos, radius)) {
                    if (Collision_TestActorVerticalTris(actor, start_pos, &ray_end, -1.0f, &best_dist, &local_hit_offset)) {
                        Level_SetCollisionHitActor(actor);
                        Level_SetCollisionHitProp(NULL);
                    }
                }
                actor = actor->next_in_room;
            }
            if (neighbor != NULL) {
                actor_list = neighbor->room->actors_head;
                neighbor = neighbor->next;
            } else {
                actor_list = NULL;
            }
        }

        {
            void * room_as_void = cur_room;
            prop = room_as_void;
        }
        while (prop != NULL) {
            if ((prop->flags & 0x200U) != 0U) {
                if (((prop->flags_5C >> 23) & 0x4U) != 0U) {
                    f32 plane_dist = start_pos[1] - prop->prop_def->bounds.min_y;
                    if ((0.0f <= plane_dist) && (plane_dist < best_dist)) {
                        best_dist = plane_dist;
                        Level_SetCollisionHitActor(NULL);
                        Level_SetCollisionHitProp(prop);
                    }
                } else if (Collision_TestBoundingSpheres(&prop->pos, start_pos, radius)) {
                    RoomStaticPropDef * def = prop->prop_def;
                    Vec3f p0;
                    Vec3f p1;
                    Vec3f local_dir;
                    Matrix3x3 inv_mtx;
                    s32 is_rotated = ((prop->flags_5C >> 23) & 0x2U) != 0U;
                    s32 is_special_plane = ((prop->flags_5C >> 23) & 0x20U) != 0U;
                    s32 no_edge_margin = ((prop->flags_5C >> 23) & 0x80U) != 0U;
                    s32 best_tri = -1;

                    p0.x = start_pos[0];
                    p0.y = start_pos[1];
                    p0.z = start_pos[2];
                    p1 = ray_end;

                    if ((prop->flags_5C & 0x00800000U) != 0U) {
                        p0.x -= prop->origin.x;
                        p0.y -= prop->origin.y;
                        p0.z -= prop->origin.z;
                        p1.x -= prop->origin.x;
                        p1.y -= prop->origin.y;
                        p1.z -= prop->origin.z;
                    }

                    if (is_rotated) {
                        Matrix_BuildRotationAndInverse(prop, 0, (s32)(u64)&inv_mtx);
                        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &p0);
                        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &p1);
                    }

                    {
                        void * p1_void = &p1.x;
                        if (Collision_TestSegmentBounds2D(&def->bounds, &p0.x, p1_void)) {
                            s32 grid_mask;
                            s32 z_mask;
                            s32 x_mask;
                            s32 i;
                            Vec3f * v0;
                            Vec3f * v1;
                            Vec3f * v2;
                            Plane4f tri_plane;

                            local_dir.x = 0.0f;
                            local_dir.y = -1.0f;
                            local_dir.z = 0.0f;
                            grid_mask = Collision_TestCellGridOverlap(&def->bounds, &p0.x, &p1.x);
                            z_mask = grid_mask & 0xFF;
                            x_mask = grid_mask & 0xFF00;

                            if (is_rotated) {
                                Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &local_dir);
                            }

                            for (i = 0; i < def->tri_count; i++) {
                                u16 tri_mask = def->tri_cell_masks[i];
                                s32 hit;

                                if (((tri_mask & z_mask) == 0) || ((tri_mask & x_mask) == 0)) {
                                    continue;
                                }
                                Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);

                                if (is_rotated) {
                                    hit = Collision_IntersectSegmentTriangle(&p0.x, &local_dir.x, v0, v1, v2, &t);
                                } else {
                                    hit = Collision_IntersectRayTriangle(&p0.x, &local_dir.x, v0, v1, v2, &t);
                                }

                                if (hit && (0.0f <= t) && (t < best_dist)) {
                                    if (is_special_plane) {
                                        if (out_water_pos != NULL) {
                                            out_water_pos->x = start_pos[0];
                                            out_water_pos->y = start_pos[1] - t;
                                            out_water_pos->z = start_pos[2];
                                            Level_SetCollisionFloorProp(prop);
                                        }
                                    } else {
                                        best_dist = t;
                                        best_tri = i;
                                    }
                                } else if (!is_special_plane && (!is_rotated || !no_edge_margin)) {
                                    Vec3_ComputeTriangleNormal(&tri_plane, v0, v1, v2);
                                    if (tri_plane.ny > 0.5f) {
                                        f32 plane_t = (tri_plane.nx * p0.x) + (tri_plane.ny * p0.y) + (tri_plane.nz * p0.z) + tri_plane.d;
                                        if ((0.0f <= plane_t) && (plane_t < best_dist)) {
                                            Vec3f proj_pt;
                                            proj_pt.x = p0.x - (plane_t * tri_plane.nx);
                                            proj_pt.y = p0.y - (plane_t * tri_plane.ny);
                                            proj_pt.z = p0.z - (plane_t * tri_plane.nz);
                                            if (Collision_ClosestPointOnTriangleSq(&proj_pt, v0, v1, v2) < 0.04f) {
                                                best_dist = plane_t;
                                                best_tri = i;
                                            }
                                        }
                                    }
                                }
                            }

                            if (best_tri != -1) {
                                Level_SetCollisionHitActor(NULL);
                                Level_SetCollisionHitProp(prop);
                                if (out_plane != NULL) {
                                    Collision_GetPropTriVertices(def, best_tri, &v0, &v1, &v2);
                                    Vec3_ComputeTriangleNormal(out_plane, v0, v1, v2);
                                }
                            }
                        }
                    }
                }
            }
            prop = prop->next;
        }

        if ((cur_room->mesh_hdr->neighbor_rooms != NULL) &&
            (Level_GetCollisionHitActor() == NULL) &&
            (Level_GetCollisionHitProp() == NULL)) {
            PortalStepHit * step_hit = Collision_StepRoomAndMesh(cur_room, &step_start, &ray_end, &step_hit_pos);
            if (step_hit != NULL) {
                if ((step_hit->surface_flags & 0x1000U) != 0U) {
                    f32 step_dy = start_pos[1] - step_hit_pos.y;
                    if ((0.0f <= step_dy) && (step_dy < best_dist)) {
                        best_dist = step_dy;
                        Level_SetCollisionHitActor(NULL);
                        Level_SetCollisionHitProp(NULL);
                        if (Math_Fabsf(step_hit->surface_y_or_t) < 0.5f) {
                            Decal_SpawnImpactEffect(step_hit, start_pos, (s32)(u64)cur_room);
                        }
                    }
                }
                step_start.y = step_hit_pos.y - 0.01f;
                cur_room = step_hit->room;
                continue;
            }
        }
        cur_room = NULL;
    }

    if (best_dist == radius) {
        return FALSE;
    }

    if (Level_GetCollisionHitActor() != NULL) {
        Collision_ComputeActorCarryDelta(Level_GetCollisionHitActor(), &local_hit_offset, out_carry_delta, out_rot_delta);
    } else {
        if (out_carry_delta != NULL) {
            out_carry_delta->x = 0.0f;
            out_carry_delta->y = 0.0f;
            out_carry_delta->z = 0.0f;
            Collision_ApplyPropConveyorDelta(Level_GetCollisionHitProp(), out_carry_delta);
        }
        if (out_rot_delta != NULL) {
            out_rot_delta->x = 0.0f;
            out_rot_delta->y = 0.0f;
            out_rot_delta->z = 0.0f;
        }
    }

    out_floor_pos->x = start_pos[0];
    out_floor_pos->y = start_pos[1] - best_dist;
    out_floor_pos->z = start_pos[2];
    return TRUE;
}

s32 Collision_TestPropStaticSegment(
    PortalStaticProp * prop,
    f32 * start_pos,
    Vec3f * ray_end,
    f32 dir_y_sign,
    f32 * best_dist,
    Vec3f * out_water_pos,
    Plane4f * out_plane,
    s32 allow_special_plane,
    s32 use_segment_for_unrotated
) {
    RoomStaticPropDef * def = prop->prop_def;
    Vec3f p0;
    Vec3f p1;
    Vec3f local_dir;
    Matrix3x3 inv_mtx;
    s32 is_rotated = ((prop->flags_5C >> 23) & 0x2U) != 0U;
    s32 is_special_plane = allow_special_plane && (((prop->flags_5C >> 23) & 0x20U) != 0U);
    s32 best_tri = -1;
    void * p1_void;
    s32 grid_mask;
    s32 z_mask;
    s32 x_mask;
    s32 i;
    Vec3f * v0;
    Vec3f * v1;
    Vec3f * v2;
    f32 t;

    p0.x = start_pos[0];
    p0.y = start_pos[1];
    p0.z = start_pos[2];
    p1 = *ray_end;

    if ((prop->flags_5C & 0x00800000U) != 0U) {
        p0.x -= prop->origin.x;
        p0.y -= prop->origin.y;
        p0.z -= prop->origin.z;
        p1.x -= prop->origin.x;
        p1.y -= prop->origin.y;
        p1.z -= prop->origin.z;
    }

    if (is_rotated) {
        Matrix_BuildRotationAndInverse(prop, 0, (s32)(u64)&inv_mtx);
        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &p0);
        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &p1);
    }

    p1_void = &p1.x;
    if (!Collision_TestSegmentBounds2D(&def->bounds, &p0.x, p1_void)) {
        return FALSE;
    }

    local_dir.x = 0.0f;
    local_dir.y = dir_y_sign;
    local_dir.z = 0.0f;
    grid_mask = Collision_TestCellGridOverlap(&def->bounds, &p0.x, &p1.x);
    z_mask = grid_mask & 0xFF;
    x_mask = grid_mask & 0xFF00;

    if (is_rotated) {
        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &local_dir);
    }

    for (i = 0; i < def->tri_count; i++) {
        u16 tri_mask = def->tri_cell_masks[i];
        s32 hit;

        if (((tri_mask & z_mask) == 0) || ((tri_mask & x_mask) == 0)) {
            continue;
        }
        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);

        if (is_rotated || use_segment_for_unrotated) {
            hit = Collision_IntersectSegmentTriangle(&p0.x, &local_dir.x, v0, v1, v2, &t);
        } else {
            hit = Collision_IntersectRayTriangle(&p0.x, &local_dir.x, v0, v1, v2, &t);
        }

        if (hit && (0.0f <= t) && (t < *best_dist)) {
            if (is_special_plane) {
                if (out_water_pos != NULL) {
                    out_water_pos->x = start_pos[0];
                    out_water_pos->y = start_pos[1] - t;
                    out_water_pos->z = start_pos[2];
                    Level_SetCollisionFloorProp(prop);
                }
            } else {
                *best_dist = t;
                best_tri = i;
            }
        }
    }

    if (best_tri == -1) {
        return FALSE;
    }

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionHitProp(prop);
    if (out_plane != NULL) {
        Collision_GetPropTriVertices(def, best_tri, &v0, &v1, &v2);
        Vec3_ComputeTriangleNormal(out_plane, v0, v1, v2);
    }
    return TRUE;
}

s32 Collision_RaycastActors(
    void * start_room,
    f32 * start_pos,
    void * end_pos,
    f32 radius,
    void * out_hit_pos,
    void * out_normal,
    s32 ignore_actor,
    s32 filter_flags
) {
    WorldRoom * room = start_room;
    Vec3f * out_floor_pos = end_pos;
    Vec3f * out_carry_delta = out_hit_pos;
    Vec3f * out_rot_delta = out_normal;
    RoomNeighborNode * neighbor;
    WorldActor * actor_list;
    PortalStaticProp * prop;
    Vec3f local_hit_offset;
    Vec3f ray_end;
    f32 best_dist = radius;

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionHitProp(NULL);

    if (room == NULL) {
        return FALSE;
    }

    local_hit_offset.x = 0.0f;
    local_hit_offset.y = 0.0f;
    local_hit_offset.z = 0.0f;

    ray_end.x = start_pos[0];
    ray_end.y = start_pos[1] - best_dist;
    ray_end.z = start_pos[2];

    neighbor = (room->mesh_hdr != NULL) ? room->mesh_hdr->neighbor_rooms : NULL;
    actor_list = room->actors_head;

    while (actor_list != NULL) {
        WorldActor * actor = actor_list;
        while (actor != NULL) {
            if ((actor->prop_def != NULL) &&
                ((actor->flags_58 & 0x400U) == 0U) &&
                ((actor->flags_5C & 0x200U) != 0U)) {
                s32 skip_actor = TRUE;

                if (actor->actor_type == 0x3B) {
                    skip_actor = FALSE;
                } else if (actor->actor_type < 0x3C) {
                    if (actor->actor_type == 0x0B) {
                        ActorPoseState * pose = actor->extra_state;
                        if ((pose->state_4A < 10U) || (pose->state_4A >= 14U)) {
                            skip_actor = FALSE;
                        }
                    }
                } else if (actor->actor_type == 0x3F) {
                    skip_actor = FALSE;
                }

                if (!skip_actor && Collision_TestActorSphere(actor, start_pos, radius)) {
                    if (Collision_TestActorVerticalTris(actor, start_pos, &ray_end, -1.0f, &best_dist, &local_hit_offset)) {
                        Level_SetCollisionHitActor(actor);
                        Level_SetCollisionHitProp(NULL);
                    }
                }
            }
            actor = actor->next_in_room;
        }
        if (neighbor != NULL) {
            actor_list = neighbor->room->actors_head;
            neighbor = neighbor->next;
        } else {
            actor_list = NULL;
        }
    }

    {
        void * room_as_void = room;
        prop = room_as_void;
    }
    while (prop != NULL) {
        if (((prop->flags & 0x200U) != 0U) &&
            ((((prop->flags_5C >> 17) & 0x3FU) & (u32)filter_flags) != 0U) &&
            Collision_TestBoundingSpheres(&prop->pos, start_pos, radius)) {
            Collision_TestPropStaticSegment(prop, start_pos, &ray_end, -1.0f, &best_dist, NULL, NULL, FALSE, FALSE);
        }
        prop = prop->next;
    }

    if (best_dist == radius) {
        return FALSE;
    }

    if (Level_GetCollisionHitActor() != NULL) {
        Level_GetCollisionHitActor()->state_flags |= (u32)ignore_actor;
        out_floor_pos->x = start_pos[0];
        out_floor_pos->y = start_pos[1] - best_dist;
        out_floor_pos->z = start_pos[2];
        Collision_ComputeActorCarryDelta(Level_GetCollisionHitActor(), &local_hit_offset, out_carry_delta, out_rot_delta);
    } else {
        out_floor_pos->x = start_pos[0];
        out_floor_pos->y = start_pos[1] - best_dist;
        out_floor_pos->z = start_pos[2];
    }

    return TRUE;
}
