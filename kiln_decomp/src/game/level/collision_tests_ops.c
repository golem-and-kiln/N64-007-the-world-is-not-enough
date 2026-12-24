/* Modular unit level/collision_tests_ops: Collision_LineOfSightTest, Collision_RaycastWorldFiltered, Collision_IntersectSegmentTriangle and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

static void Collision_ClipEndpointXZ(CollisionAxisBounds * bounds, f32 * pt, f32 dx, f32 dz, s32 * out_inside);

s32 Collision_LineOfSightTest(void * start_room, f32 * start_pos, void * end_pos, f32 radius) {
    WorldRoom * room = start_room;
    Vec3f * out_ceiling_pos = end_pos;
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
    ray_end.y = start_pos[1] + best_dist;
    ray_end.z = start_pos[2];

    neighbor = (room->mesh_hdr != NULL) ? room->mesh_hdr->neighbor_rooms : NULL;
    actor_list = room->actors_head;

    while (actor_list != NULL) {
        WorldActor * actor = actor_list;
        while (actor != NULL) {
            if ((actor->prop_def != NULL) &&
                ((actor->flags_58 & 0x400U) == 0U) &&
                ((actor->flags_5C & 0x200U) != 0U) &&
                Collision_TestActorSphere(actor, start_pos, radius)) {
                if (Collision_TestActorVerticalTris(actor, start_pos, &ray_end, 1.0f, &best_dist, &local_hit_offset)) {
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
        void * room_as_void = room;
        prop = room_as_void;
    }
    while (prop != NULL) {
        if (((prop->flags & 0x200U) != 0U) &&
            Collision_TestBoundingSpheres(&prop->pos, start_pos, radius)) {
            Collision_TestPropStaticSegment(prop, start_pos, &ray_end, 1.0f, &best_dist, NULL, NULL, FALSE, TRUE);
        }
        prop = prop->next;
    }

    if (best_dist == radius) {
        return FALSE;
    }

    out_ceiling_pos->x = start_pos[0];
    out_ceiling_pos->y = start_pos[1] + best_dist;
    out_ceiling_pos->z = start_pos[2];
    return TRUE;
}

s32 Collision_RaycastWorldFiltered(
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
                    Collision_TestPropStaticSegment(prop, start_pos, &ray_end, -1.0f, &best_dist, out_water_pos, out_plane, TRUE, TRUE);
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

s32 Collision_IntersectSegmentTriangle(f32 * seg_start, f32 * seg_end, void * vtx_a, void * vtx_b, void * vtx_c, f32 * out_hit_pos) {
    Vec3f * va = vtx_a;
    Vec3f * vb = vtx_b;
    Vec3f * vc = vtx_c;
    Vec3f edge1;
    Vec3f edge2;
    Vec3f pvec;
    Vec3f tvec;
    Vec3f qvec;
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

    pvec.x = (seg_end[1] * edge2.z) - (seg_end[2] * edge2.y);
    pvec.y = (seg_end[2] * edge2.x) - (seg_end[0] * edge2.z);
    pvec.z = (seg_end[0] * edge2.y) - (seg_end[1] * edge2.x);

    det = (edge1.x * pvec.x) + (edge1.y * pvec.y) + (edge1.z * pvec.z);
    if (det < 1e-10f) {
        return FALSE;
    }

    tvec.x = seg_start[0] - va->x;
    tvec.y = seg_start[1] - va->y;
    tvec.z = seg_start[2] - va->z;

    u_unscaled = (tvec.x * pvec.x) + (tvec.y * pvec.y) + (tvec.z * pvec.z);
    if (((f64)u_unscaled < 0.0) || (det < u_unscaled)) {
        return FALSE;
    }

    qvec.x = (tvec.y * edge1.z) - (tvec.z * edge1.y);
    qvec.y = (tvec.z * edge1.x) - (tvec.x * edge1.z);
    qvec.z = (tvec.x * edge1.y) - (tvec.y * edge1.x);

    v_unscaled = (seg_end[0] * qvec.x) + (seg_end[1] * qvec.y) + (seg_end[2] * qvec.z);
    if (((f64)v_unscaled < 0.0) || (det < (u_unscaled + v_unscaled))) {
        return FALSE;
    }

    inv_det = (f32)(1.0 / (f64)det);
    *out_hit_pos = ((edge2.x * qvec.x) + (edge2.y * qvec.y) + (edge2.z * qvec.z)) * inv_det;
    return TRUE;
}

s32 Collision_IntersectSegmentTriangleNoCull(f32 * seg_start, f32 * seg_end, void * vtx_a, void * vtx_b, void * vtx_c, f32 * out_hit_pos) {
    Vec3f * va = vtx_a;
    Vec3f * vb = vtx_b;
    Vec3f * vc = vtx_c;
    Vec3f edge1;
    Vec3f edge2;
    Vec3f pvec;
    Vec3f tvec;
    Vec3f qvec;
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

    pvec.x = (seg_end[1] * edge2.z) - (seg_end[2] * edge2.y);
    pvec.y = (seg_end[2] * edge2.x) - (seg_end[0] * edge2.z);
    pvec.z = (seg_end[0] * edge2.y) - (seg_end[1] * edge2.x);

    det = (edge1.x * pvec.x) + (edge1.y * pvec.y) + (edge1.z * pvec.z);
    if ((det > -1e-10f) && (det < 1e-10f)) {
        return FALSE;
    }

    inv_det = (f32)(1.0 / (f64)det);
    tvec.x = seg_start[0] - va->x;
    tvec.y = seg_start[1] - va->y;
    tvec.z = seg_start[2] - va->z;

    u_unscaled = ((tvec.x * pvec.x) + (tvec.y * pvec.y) + (tvec.z * pvec.z)) * inv_det;
    if (((f64)u_unscaled < 0.0) || ((f64)u_unscaled > 1.0)) {
        return FALSE;
    }

    qvec.x = (tvec.y * edge1.z) - (tvec.z * edge1.y);
    qvec.y = (tvec.z * edge1.x) - (tvec.x * edge1.z);
    qvec.z = (tvec.x * edge1.y) - (tvec.y * edge1.x);

    v_unscaled = ((seg_end[0] * qvec.x) + (seg_end[1] * qvec.y) + (seg_end[2] * qvec.z)) * inv_det;
    if (((f64)v_unscaled < 0.0) || ((f64)(u_unscaled + v_unscaled) > 1.0)) {
        return FALSE;
    }

    *out_hit_pos = ((edge2.x * qvec.x) + (edge2.y * qvec.y) + (edge2.z * qvec.z)) * inv_det;
    return TRUE;
}

static void Collision_ClipEndpointXZ(CollisionAxisBounds * bounds, f32 * pt, f32 dx, f32 dz, s32 * out_inside) {
    if (dx != 0.0f) {
        if (pt[0] <= bounds->min_x) {
            f32 t = (bounds->min_x - pt[0]) / dx;
            f32 z = pt[2] + (dz * t);
            if ((bounds->min_z < z) && (z < bounds->max_z)) {
                *out_inside = TRUE;
                pt[0] = bounds->min_x;
                pt[2] = z;
            }
        }
        if (bounds->max_x <= pt[0]) {
            f32 t = (bounds->max_x - pt[0]) / dx;
            f32 z = pt[2] + (dz * t);
            if ((bounds->min_z < z) && (z < bounds->max_z)) {
                *out_inside = TRUE;
                pt[0] = bounds->max_x;
                pt[2] = z;
            }
        }
    }

    if (dz != 0.0f) {
        if (pt[2] <= bounds->min_z) {
            f32 t = (bounds->min_z - pt[2]) / dz;
            f32 x = pt[0] + (dx * t);
            if ((bounds->min_x < x) && (x < bounds->max_x)) {
                *out_inside = TRUE;
                pt[0] = x;
                pt[2] = bounds->min_z;
            }
        }
        if (bounds->max_z <= pt[2]) {
            f32 t = (bounds->max_z - pt[2]) / dz;
            f32 x = pt[0] + (dx * t);
            if ((bounds->min_x < x) && (x < bounds->max_x)) {
                *out_inside = TRUE;
                pt[0] = x;
                pt[2] = bounds->max_z;
            }
        }
    }
}

s32 Collision_TestSegmentRoomBounds(void * room, f32 * seg_start, f32 * seg_end) {
    WorldRoom * rm = room;
    RoomBoundsBox * box = rm->col_bounds;
    CollisionAxisBounds * b = &box->bounds;
    f32 dx = seg_end[0] - seg_start[0];
    f32 dz = seg_end[2] - seg_start[2];
    s32 inside = FALSE;

    if (((b->min_x < seg_start[0]) && (seg_start[0] < b->max_x)) ||
        ((b->min_x < seg_end[0]) && (seg_end[0] < b->max_x))) {
        inside = TRUE;
    }
    if (((b->min_z < seg_start[2]) && (seg_start[2] < b->max_z)) ||
        ((b->min_z < seg_end[2]) && (seg_end[2] < b->max_z))) {
        inside = TRUE;
    }

    Collision_ClipEndpointXZ(b, seg_start, dx, dz, &inside);
    if (!inside) {
        return FALSE;
    }

    dx = seg_end[0] - seg_start[0];
    dz = seg_end[2] - seg_start[2];
    Collision_ClipEndpointXZ(b, seg_end, dx, dz, &inside);
    return inside;
}

s32 Collision_TestCellGridOverlap(void * cell_bounds, f32 * seg_start, f32 * seg_end) {
    CollisionAxisBounds * bounds = cell_bounds;
    f32 cell_x = (bounds->max_x - bounds->min_x) * 0.125f;
    f32 cell_z = (bounds->max_z - bounds->min_z) * 0.125f;
    s32 mask_x;
    s32 mask_z;

    if (cell_x == 0.0f) {
        gCollisionGridCellTMinX = 0.0f;
        gCollisionGridCellTMaxX = 0.0f;
    } else {
        gCollisionGridCellTMinX = (seg_start[0] - bounds->min_x) / cell_x;
        gCollisionGridCellTMaxX = (seg_end[0] - bounds->min_x) / cell_x;
    }

    if (cell_z == 0.0f) {
        gCollisionGridCellTMinZ = 0.0f;
        gCollisionGridCellTMaxZ = 0.0f;
    } else {
        gCollisionGridCellTMinZ = (seg_start[2] - bounds->min_z) / cell_z;
        gCollisionGridCellTMaxZ = (seg_end[2] - bounds->min_z) / cell_z;
    }

    if (gCollisionGridCellTMaxX < gCollisionGridCellTMinX) {
        f32 tmp = gCollisionGridCellTMinX;
        gCollisionGridCellTMinX = gCollisionGridCellTMaxX;
        gCollisionGridCellTMaxX = tmp;
    }
    if (gCollisionGridCellTMaxZ < gCollisionGridCellTMinZ) {
        f32 tmp = gCollisionGridCellTMinZ;
        gCollisionGridCellTMinZ = gCollisionGridCellTMaxZ;
        gCollisionGridCellTMaxZ = tmp;
    }

    if (gCollisionGridCellTMinX < 0.0f) {
        gCollisionGridCellTMinX = 0.0f;
    }
    if (gCollisionGridCellTMaxX < 0.0f) {
        gCollisionGridCellTMaxX = 0.0f;
    }
    if (gCollisionGridCellTMinZ < 0.0f) {
        gCollisionGridCellTMinZ = 0.0f;
    }
    if (gCollisionGridCellTMaxZ < 0.0f) {
        gCollisionGridCellTMaxZ = 0.0f;
    }

    if (7.0f < gCollisionGridCellTMinX) {
        gCollisionGridCellTMinX = 7.0f;
    }
    if (7.0f < gCollisionGridCellTMaxX) {
        gCollisionGridCellTMaxX = 7.0f;
    }
    if (7.0f < gCollisionGridCellTMinZ) {
        gCollisionGridCellTMinZ = 7.0f;
    }
    if (7.0f < gCollisionGridCellTMaxZ) {
        gCollisionGridCellTMaxZ = 7.0f;
    }

    mask_x = (0xFF << (s32)gCollisionGridCellTMinX) & (0xFF >> (7 - (s32)gCollisionGridCellTMaxX));
    mask_z = (0xFF << (s32)gCollisionGridCellTMinZ) & (0xFF >> (7 - (s32)gCollisionGridCellTMaxZ));

    return ((mask_x & 0xFF) << 8) | (mask_z & 0xFF);
}

s32 Collision_SweepRoomGeometry(
    void * tri_test_fn,
    void * room,
    f32 * start_pos,
    f32 * end_pos,
    void * out_hit_pos,
    f32 radius,
    void * out_normal,
    u8 check_props,
    s32 filter_flags
) {
    WorldRoom * rm = room;
    Vec3f * hit_pos_out = out_hit_pos;
    Plane4f * plane_out = out_normal;
    union {
        void * raw;
        CollisionTriTestFn fn;
    } test_fn_u;
    Vec3f seg_end;
    RoomNeighborNode * neighbor;
    WorldActor * actor_list;
    WorldRoom * list_owner;
    PortalStaticProp * prop;
    f32 best_t = radius;

    test_fn_u.raw = tri_test_fn;

    seg_end.x = start_pos[0] + (end_pos[0] * best_t);
    seg_end.y = start_pos[1] + (end_pos[1] * best_t);
    seg_end.z = start_pos[2] + (end_pos[2] * best_t);

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionHitProp(NULL);

    if (rm == NULL) {
        return FALSE;
    }

    neighbor = (rm->mesh_hdr != NULL) ? rm->mesh_hdr->neighbor_rooms : NULL;
    list_owner = rm;
    actor_list = rm->actors_head;

    while (actor_list != NULL) {
        WorldActor * actor = actor_list;
        while (actor != NULL) {
            if (((list_owner == rm) || ((actor->flags_58 & 0x20000U) != 0U)) &&
                ((actor->flags_58 & 0x400U) == 0U) &&
                ((actor->flags_5C & 0x400U) != 0U)) {
                s32 skip = FALSE;

                if (((s32)(u64)actor != filter_flags) && ((actor->flags_5C & 0x800U) != 0U)) {
                    if ((TwineRandom_Range(2) == 0U) && (check_props == 0U)) {
                        skip = TRUE;
                    }
                }

                if (!skip) {
                    RoomStaticPropDef * def = actor->prop_def;
                    f32 sphere_rad;
                    Vec3f closest;

                    if ((def != NULL) && ((def->mesh_flags & 0x10U) != 0U)) {
                        sphere_rad = actor->radius;
                    } else {
                        sphere_rad = actor->radius * actor->height;
                    }

                    Vec3_PointToSegmentDistanceSq(&closest, start_pos, &seg_end, &actor->pos);
                    if (Vec3_Distance(&actor->pos, &closest) < sphere_rad) {
                        Vec3s inv_rot;
                        Matrix3x3 inv_mtx;
                        Vec3f local_start;
                        Vec3f local_end;

                        inv_rot.x = (s16)(-actor->rot.x);
                        inv_rot.y = (s16)(-actor->rot.y);
                        inv_rot.z = (s16)(-actor->rot.z);
                        Math_Matrix3x3FromEulerYXZ(&inv_rot, &inv_mtx);

                        local_start.x = start_pos[0] - actor->pos.x;
                        local_start.y = start_pos[1] - actor->pos.y;
                        local_start.z = start_pos[2] - actor->pos.z;
                        local_end.x = seg_end.x - actor->pos.x;
                        local_end.y = seg_end.y - actor->pos.y;
                        local_end.z = seg_end.z - actor->pos.z;

                        Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_start);
                        Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_end);

                        if (Collision_TestSegmentAabb(&def->bounds, &local_start, &local_end)) {
                            Vec3f local_dir;
                            s32 grid_mask = Collision_TestCellGridOverlap(&def->bounds, &local_start.x, &local_end.x);
                            local_dir.x = end_pos[0];
                            local_dir.y = end_pos[1];
                            local_dir.z = end_pos[2];
                            s32 z_mask = grid_mask & 0xFF;
                            s32 x_mask = grid_mask & 0xFF00;
                            s32 best_tri = -1;
                            s32 i;
                            Vec3f * v0;
                            Vec3f * v1;
                            Vec3f * v2;
                            f32 t;

                            Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_dir);

                            for (i = 0; i < def->tri_count; i++) {
                                u16 tri_mask = def->tri_cell_masks[i];
                                if (((tri_mask & z_mask) == 0) || ((tri_mask & x_mask) == 0)) {
                                    continue;
                                }
                                Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                                if (test_fn_u.fn(&local_start.x, &local_dir.x, v0, v1, v2, &t)) {
                                    if ((0.0f <= t) && (t < best_t)) {
                                        best_t = t;
                                        best_tri = i;
                                    }
                                }
                            }

                            if (best_tri != -1) {
                                Level_SetCollisionHitActor(actor);
                                Level_SetCollisionHitProp(NULL);
                                if (plane_out != NULL) {
                                    Collision_GetPropTriVertices(def, best_tri, &v0, &v1, &v2);
                                    Vec3_ComputeTriangleNormal(plane_out, v0, v1, v2);
                                }
                            }
                        }
                    }
                }
            }
            actor = actor->next_in_room;
        }

        if (neighbor != NULL) {
            list_owner = neighbor->room;
            actor_list = list_owner->actors_head;
            neighbor = neighbor->next;
        } else {
            actor_list = NULL;
        }
    }

    {
        void * rm_void = rm;
        prop = rm_void;
    }
    while (prop != NULL) {
        if (((prop->flags & 0x200U) != 0U) &&
            (((prop->flags_5C >> 23) & 0x10U) == 0U)) {
            Vec3f closest;
            f32 dist;

            Vec3_PointToSegmentDistanceSq(&closest, start_pos, &seg_end, &prop->pos);
            dist = Vec3_Distance(&prop->pos, &closest);
            if (dist < prop->radius) {
                RoomStaticPropDef * def = prop->prop_def;
                Vec3f p0;
                Vec3f p1;
                Vec3f local_dir;
                Matrix3x3 inv_mtx;
                s32 is_rotated = ((prop->flags_5C >> 23) & 0x2U) != 0U;
                void * p1_void;

                local_dir.x = end_pos[0];
                local_dir.y = end_pos[1];
                local_dir.z = end_pos[2];

                p0.x = start_pos[0];
                p0.y = start_pos[1];
                p0.z = start_pos[2];
                p1 = seg_end;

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
                if (Collision_TestSegmentBounds2D(&def->bounds, &p0.x, p1_void)) {
                    s32 grid_mask = Collision_TestCellGridOverlap(&def->bounds, &p0.x, &p1.x);
                    s32 z_mask = grid_mask & 0xFF;
                    s32 x_mask = grid_mask & 0xFF00;
                    s32 best_tri = -1;
                    s32 i;
                    Vec3f * v0;
                    Vec3f * v1;
                    Vec3f * v2;
                    f32 t;

                    if (is_rotated) {
                        Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &local_dir);
                    }

                    for (i = 0; i < def->tri_count; i++) {
                        u16 tri_mask = def->tri_cell_masks[i];
                        if (((tri_mask & z_mask) == 0) || ((tri_mask & x_mask) == 0)) {
                            continue;
                        }
                        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                        if (test_fn_u.fn(&p0.x, &local_dir.x, v0, v1, v2, &t)) {
                            if ((0.0f <= t) && (t < best_t)) {
                                best_t = t;
                                best_tri = i;
                            }
                        }
                    }

                    if (best_tri != -1) {
                        Level_SetCollisionHitActor(NULL);
                        Level_SetCollisionHitProp(prop);
                        if (plane_out != NULL) {
                            Collision_GetPropTriVertices(def, best_tri, &v0, &v1, &v2);
                            Vec3_ComputeTriangleNormal(plane_out, v0, v1, v2);
                        }
                    }
                }
            }
        }
        prop = prop->next;
    }

    if (best_t < radius) {
        if (hit_pos_out != NULL) {
            hit_pos_out->x = start_pos[0] + (best_t * end_pos[0]);
            hit_pos_out->y = start_pos[1] + (best_t * end_pos[1]);
            hit_pos_out->z = start_pos[2] + (best_t * end_pos[2]);
        }
        return TRUE;
    }

    return FALSE;
}

s32 Collision_FindFloorBelowPoint(void * room, f32 * origin, void * dir, f32 step_dist) {
    WorldRoom * rm = room;
    Vec3f * ray_dir = dir;
    Vec3f seg_end;
    Vec3f hit_pos;
    PortalStaticProp * prop;
    f32 best_dist = 175.0f;

    seg_end.x = origin[0] + (ray_dir->x * step_dist);
    seg_end.y = origin[1] + (ray_dir->y * step_dist);
    seg_end.z = origin[2] + (ray_dir->z * step_dist);

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionHitProp(NULL);

    if (!WorldRoom_ContainsPoint(origin, rm)) {
        return FALSE;
    }

    prop = rm->props_head;
    while (prop != NULL) {
        if ((((prop->flags_5C >> 23) & 0x10U) == 0U) &&
            ((prop->flags & 0x200U) != 0U) &&
            Collision_TestBoundingSpheres(&prop->pos, origin, step_dist)) {
            RoomStaticPropDef * def = prop->prop_def;
            Vec3f p0;
            Vec3f p1;
            Vec3f local_dir;
            Matrix3x3 inv_mtx;
            s32 is_rotated = ((prop->flags_5C >> 23) & 0x2U) != 0U;

            p0.x = origin[0];
            p0.y = origin[1];
            p0.z = origin[2];
            p1 = seg_end;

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

            if (Collision_TestSegmentAabbExpanded(&def->bounds, &p0.x, &p1.x, 1.0f)) {
                f32 best_t = 175.0f;
                f32 dist;

                local_dir.x = p1.x - p0.x;
                local_dir.y = p1.y - p0.y;
                local_dir.z = p1.z - p0.z;

                {
                    f32 tx_min = (def->bounds.min_x - p0.x) / local_dir.x;
                    if ((0.0f < tx_min) && (tx_min < best_t)) {
                        f32 hit_z = p0.z + (local_dir.z * tx_min);
                        if ((def->bounds.min_z < hit_z) && (hit_z < def->bounds.max_z)) {
                            best_t = tx_min;
                        }
                    }
                }
                {
                    f32 tx_max = (def->bounds.max_x - p0.x) / local_dir.x;
                    if ((0.0f < tx_max) && (tx_max < best_t)) {
                        f32 hit_z = p0.z + (local_dir.z * tx_max);
                        if ((def->bounds.min_z < hit_z) && (hit_z < def->bounds.max_z)) {
                            best_t = tx_max;
                        }
                    }
                }
                {
                    f32 tz_max = (def->bounds.max_z - p0.z) / local_dir.z;
                    if ((0.0f < tz_max) && (tz_max < best_t)) {
                        f32 hit_x = p0.x + (local_dir.x * tz_max);
                        if ((def->bounds.min_x < hit_x) && (hit_x < def->bounds.max_x)) {
                            best_t = tz_max;
                        }
                    }
                }
                {
                    f32 tz_min = (def->bounds.min_z - p0.z) / local_dir.z;
                    if ((0.0f < tz_min) && (tz_min < best_t)) {
                        f32 hit_x = p0.x + (local_dir.x * tz_min);
                        if ((def->bounds.min_x < hit_x) && (hit_x < def->bounds.max_x)) {
                            best_t = tz_min;
                        }
                    }
                }

                dist = best_t * step_dist;
                if (dist < best_dist) {
                    best_dist = dist;
                    hit_pos.x = origin[0] + (ray_dir->x * dist);
                    hit_pos.y = origin[1] + (ray_dir->y * dist);
                    hit_pos.z = origin[2] + (ray_dir->z * dist);
                    Level_SetCollisionHitProp(prop);
                }
            }
        }
        prop = prop->next;
    }

    (void)hit_pos;
    return (best_dist != 175.0f) ? TRUE : FALSE;
}

void * Collision_TestSegmentActorMesh(
    void ** actor_slot,
    void * start_pos,
    f32 * end_pos,
    s32 mesh_flags,
    void * out_hit_pos,
    u8 check_cull,
    u8 use_approx,
    s32 filter_flags
) {
    WorldActor * actor = (actor_slot != NULL) ? *actor_slot : NULL;
    Vec3f * seg_start = start_pos;
    Vec3f * hit_pos = out_hit_pos;
    Vec3f seg_dir;
    Vec3f best_hit_pos;
    WorldActor * best_actor = NULL;
    f32 best_dist = 4096.0f;
    f32 seg_len;
    s32 best_zone = -1;

    (void)mesh_flags;

    best_hit_pos.x = 0.0f;
    best_hit_pos.y = 0.0f;
    best_hit_pos.z = 0.0f;

    seg_dir.x = end_pos[0] - seg_start->x;
    seg_dir.y = end_pos[1] - seg_start->y;
    seg_dir.z = end_pos[2] - seg_start->z;
    seg_len = Vec3_Normalize(&seg_dir, &seg_dir);

    Level_SetCollisionHitProp(NULL);
    Level_SetCollisionHitActor(NULL);

    while (actor != NULL) {
        if (((s32)(u64)actor != filter_flags) &&
            ((actor->flags_58 & 0x400U) == 0U) &&
            ((actor->flags_5C & 0x400U) != 0U)) {
            f32 approx_rad = ((gAi_ApplyCollisionStep_State == 0x19) && (actor->actor_type == 1)) ? 2.5f : 1.5f;
            Vec3f actor_closest;

            Vec3_PointToSegmentDistanceSq(&actor_closest, seg_start, end_pos, &actor->pos);
            if (Vec3_DistanceSq(&actor_closest, &actor->pos) < (approx_rad * approx_rad)) {
                s32 zone_idx;
                s32 hit_zone = -1;
                f32 best_zone_dist = 4096.0f;

                for (zone_idx = 0; zone_idx < 14; zone_idx++) {
                    ActorHitZoneEntry * entry = &gActorHitZoneTable[zone_idx];
                    ActorSkeletonState * skel;
                    Vec3f pt_a;
                    Vec3f pt_b;
                    Vec3f zone_seg_dir;
                    Vec3f zone_closest;
                    Vec3f aabb_min;
                    Vec3f aabb_max;
                    f32 zone_rad;
                    f32 clipped_len;

                    if (entry->bone_primary == -1) {
                        continue;
                    }

                    skel = actor->skeleton;
                    if (entry->bone_secondary == entry->zone_flags) {
                        pt_a = skel->bone_positions_a[entry->bone_secondary];
                    } else {
                        pt_a = skel->bone_positions_b[entry->bone_secondary];
                    }
                    pt_b = skel->bone_positions_b[entry->zone_flags];

                    zone_seg_dir.x = pt_b.x - pt_a.x;
                    zone_seg_dir.y = pt_b.y - pt_a.y;
                    zone_seg_dir.z = pt_b.z - pt_a.z;
                    Vec3_Normalize(&zone_seg_dir, &zone_seg_dir);

                    zone_rad = entry->radius_scale * approx_rad;
                    clipped_len = seg_len - zone_rad;

                    if (Collision_TestSegmentSegment(
                            &aabb_min,
                            &aabb_max,
                            &pt_a,
                            &zone_closest,
                            &seg_start->x,
                            &seg_dir,
                            (f32)((f64)zone_rad * 0.5),
                            clipped_len)) {
                        f32 hit_d = Vec3_Distance(&aabb_min, &aabb_max);
                        if (hit_d < zone_rad) {
                            *hit_pos = aabb_min;
                            hit_zone = zone_idx;
                            break;
                        }
                    }

                    if ((hit_zone != -1) && (Vec3_Distance(seg_start, hit_pos) < best_zone_dist)) {
                        best_zone_dist = Vec3_Distance(seg_start, hit_pos);
                    }
                }

                if (hit_zone != -1) {
                    f32 dist_to_hit = Vec3_Distance(seg_start, hit_pos);
                    if (dist_to_hit < best_dist) {
                        best_dist = dist_to_hit;
                        best_actor = actor;
                        best_zone = hit_zone;
                        best_hit_pos = *hit_pos;
                    }
                } else if ((check_cull != 0U) && (use_approx != 0U)) {
                    actor->state_flags |= 0x4U;
                }
            }
        }
        actor = actor->next_in_room;
    }

    if (best_actor != NULL) {
        Level_SetCollisionHitActor(best_actor);
        *hit_pos = best_hit_pos;
        if (check_cull != 0U) {
            ActorPoseState * pose = best_actor->extra_state;
            if ((best_actor->actor_type == 1) || (best_actor->actor_type == 0x4C)) {
                pose->hit_zone_flags_88 = (pose->hit_zone_flags_88 & 0xFFE1FFFFU) |
                                          (((u32)gActorHitZoneTable[best_zone].bone_primary & 0xFU) << 17);
            } else if ((best_actor->actor_type == 2) ||
                       (best_actor->actor_type == 0x4D) ||
                       (best_actor->actor_type == 3)) {
                pose->shooter_or_filter = mesh_flags;
                pose->hit_zone_flags_18C = (pose->hit_zone_flags_18C & 0xFFFF0FFFU) |
                                           (((u32)gActorHitZoneTable[best_zone].bone_primary & 0xFU) << 12);
            }
        }
        return best_actor;
    }

    return NULL;
}

s32 Collision_CheckSphereAabbBounds(RoomStaticPropDef * def, Vec3f * local_pos, f32 radius) {
    CollisionAxisBounds * b = &def->bounds;

    if (((local_pos->x + radius) <= b->min_x) || (b->max_x <= (local_pos->x - radius))) {
        return FALSE;
    }
    if (((local_pos->z + radius) <= b->min_z) || (b->max_z <= (local_pos->z - radius))) {
        return FALSE;
    }
    if (((local_pos->y + radius) <= b->min_y) || (b->max_y <= (local_pos->y - radius))) {
        return FALSE;
    }
    return TRUE;
}
