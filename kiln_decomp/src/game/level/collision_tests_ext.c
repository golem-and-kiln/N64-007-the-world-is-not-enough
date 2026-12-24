/* Modular unit level/collision_tests_ext: Collision_ResolveSphereSlide, Collision_MoveActorWithCollision, Collision_SlideActorAgainstWorld and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

static s32 Collision_MoveSlideInternal(
    void * actor,
    void * start_room,
    void * start_pos,
    f32 * target_pos,
    void * out_pos,
    f32 radius,
    f32 step_height,
    f32 gravity,
    s32 move_flags,
    s32 * out_ground,
    void ** out_room,
    void ** out_hit_actor,
    s32 use_hit_zone_sep
);
static s32 Collision_PushSphereOutOfTri(
    Vec3f * local_pos,
    f32 * world_pos,
    Vec3f * contact_out,
    Vec3f * v0,
    Vec3f * v1,
    Vec3f * v2,
    f32 radius,
    f32 radius_sq,
    f32 step_height,
    s32 use_step_cull,
    Matrix3x3 * rot_mtx,
    s32 apply_rot
);

static s32 Collision_PushSphereOutOfTri(
    Vec3f * local_pos,
    f32 * world_pos,
    Vec3f * contact_out,
    Vec3f * v0,
    Vec3f * v1,
    Vec3f * v2,
    f32 radius,
    f32 radius_sq,
    f32 step_height,
    s32 use_step_cull,
    Matrix3x3 * rot_mtx,
    s32 apply_rot
) {
    Plane4f plane;
    f32 dist;
    Vec3f push_delta;

    Vec3_ComputeTriangleNormal(&plane, v0, v1, v2);
    dist = (plane.nx * local_pos->x) + (plane.ny * local_pos->y) + (plane.nz * local_pos->z) + plane.d;
    if ((dist <= 0.0f) || (radius <= dist)) {
        return FALSE;
    }

    contact_out->x = local_pos->x - (dist * plane.nx);
    contact_out->y = local_pos->y - (dist * plane.ny);
    contact_out->z = local_pos->z - (dist * plane.nz);

    if (Math_Solve3x3LinearSystem(contact_out, (s32)(u64)v0, (s32)(u64)v1, (s32)(u64)v2, &plane)) {
        f32 push_dist = radius - dist;
        push_delta.x = push_dist * plane.nx;
        push_delta.y = push_dist * plane.ny;
        push_delta.z = push_dist * plane.nz;
    } else {
        Vec3f closest_edge;
        Vec3f tmp_a;
        Vec3f tmp_b;
        Vec3f tmp_c;
        f32 d0;
        f32 d1;
        f32 d2;
        f32 min_d_sq;
        f32 push_factor;

        if (use_step_cull) {
            f32 min_y = local_pos->y - step_height;
            if ((v0->y < min_y) && (v1->y < min_y) && (v2->y < min_y)) {
                return FALSE;
            }
        }

        Vec3_PointToSegmentDistanceSq(&tmp_a, v0, v1, local_pos);
        d0 = Vec3_DistanceSq(&tmp_a, local_pos);
        Vec3_PointToSegmentDistanceSq(&tmp_b, v1, v2, local_pos);
        d1 = Vec3_DistanceSq(&tmp_b, local_pos);
        Vec3_PointToSegmentDistanceSq(&tmp_c, v2, v0, local_pos);
        d2 = Vec3_DistanceSq(&tmp_c, local_pos);

        min_d_sq = d0;
        closest_edge = tmp_a;
        if ((d1 < min_d_sq) && (d1 < d2)) {
            min_d_sq = d1;
            closest_edge = tmp_b;
        } else if ((d2 < min_d_sq) && (d2 < d1)) {
            min_d_sq = d2;
            closest_edge = tmp_c;
        }

        if (radius_sq <= min_d_sq) {
            return FALSE;
        }

        push_factor = (f32)(1.0 - (f64)(Math_SqrtfSafe(min_d_sq) / radius));
        push_delta.x = push_factor * (local_pos->x - closest_edge.x);
        push_delta.y = push_factor * (local_pos->y - closest_edge.y);
        push_delta.z = push_factor * (local_pos->z - closest_edge.z);
    }

    local_pos->x += push_delta.x;
    local_pos->y += push_delta.y;
    local_pos->z += push_delta.z;

    if (apply_rot && (rot_mtx != NULL)) {
        Math_Matrix3x3RotateVec3InPlace(rot_mtx, &push_delta);
    }

    world_pos[0] += push_delta.x;
    world_pos[1] += push_delta.y;
    world_pos[2] += push_delta.z;
    return TRUE;
}

s32 Collision_ResolveSphereSlide(
    void * room,
    f32 * pos,
    void * vel,
    f32 radius,
    s32 step_flags,
    s32 * out_ground,
    void ** out_hit_room,
    s32 filter_flags
) {
    WorldRoom * cur_room = room;
    Vec3f * contact_out = vel;
    f32 radius_sq = radius * radius;
    u8 hit_any = FALSE;
    RoomNeighborNode * neighbor_head;
    RoomNeighborNode * neighbor_cur;
    u16 stamp;

    if (cur_room == NULL) {
        return FALSE;
    }

    gCamera_RenderSceneForViewport_Counter++;
    stamp = gCamera_RenderSceneForViewport_Counter;
    neighbor_head = cur_room->mesh_hdr->neighbor_rooms;
    neighbor_cur = neighbor_head;

    while (cur_room != NULL) {
        WorldActor * actor = cur_room->actors_head;
        PortalStaticProp * prop;

        cur_room->mesh_hdr->frame_stamp = stamp;

        while (actor != NULL) {
            if (((s32)(u64)actor != filter_flags) &&
                (actor->prop_def != NULL) &&
                ((actor->flags_58 & 0x400U) == 0U) &&
                ((actor->flags_5C & 0x200U) != 0U) &&
                Collision_TestActorSphere(actor, pos, radius)) {
                RoomStaticPropDef * def = actor->prop_def;
                Vec3s inv_rot;
                Matrix3x3 inv_mtx;
                Matrix3x3 fwd_mtx;
                Vec3f local_pos;
                s32 i;
                Vec3f * v0;
                Vec3f * v1;
                Vec3f * v2;

                inv_rot.x = (s16)(-actor->rot.x);
                inv_rot.y = (s16)(-actor->rot.y);
                inv_rot.z = (s16)(-actor->rot.z);
                Math_Matrix3x3FromEulerYXZ(&inv_rot, &inv_mtx);

                {
                    Vec3s fwd_rot;
                    fwd_rot.x = (s16)actor->rot.x;
                    fwd_rot.y = (s16)actor->rot.y;
                    fwd_rot.z = (s16)actor->rot.z;
                    Math_Matrix3x3FromEulerZYX(&fwd_rot, &fwd_mtx);
                }

                local_pos.x = pos[0] - actor->pos.x;
                local_pos.y = pos[1] - actor->pos.y;
                local_pos.z = pos[2] - actor->pos.z;
                Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_pos);

                if (Collision_CheckSphereAabbBounds(def, &local_pos, radius)) {
                    for (i = 0; i < def->tri_count; i++) {
                        Plane4f plane;
                        f32 dist;

                        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                        Vec3_ComputeTriangleNormal(&plane, v0, v1, v2);
                        dist = (plane.nx * local_pos.x) + (plane.ny * local_pos.y) + (plane.nz * local_pos.z) + plane.d;
                        if ((0.0f < dist) && (dist < radius)) {
                            Vec3f push_delta;
                            contact_out->x = local_pos.x - (dist * plane.nx);
                            contact_out->y = local_pos.y - (dist * plane.ny);
                            contact_out->z = local_pos.z - (dist * plane.nz);

                            if (Math_Solve3x3LinearSystem(contact_out, (s32)(u64)v0, (s32)(u64)v1, (s32)(u64)v2, &plane)) {
                                f32 push_dist = radius - dist;
                                push_delta.x = push_dist * plane.nx;
                                push_delta.y = push_dist * plane.ny;
                                push_delta.z = push_dist * plane.nz;
                            } else {
                                Vec3f closest_edge;
                                Vec3f tmp_a;
                                Vec3f tmp_b;
                                Vec3f tmp_c;
                                f32 d0;
                                f32 d1;
                                f32 d2;
                                f32 min_d_sq;
                                f32 push_factor;

                                Vec3_PointToSegmentDistanceSq(&tmp_a, v0, v1, &local_pos);
                                d0 = Vec3_DistanceSq(&tmp_a, &local_pos);
                                Vec3_PointToSegmentDistanceSq(&tmp_b, v1, v2, &local_pos);
                                d1 = Vec3_DistanceSq(&tmp_b, &local_pos);
                                Vec3_PointToSegmentDistanceSq(&tmp_c, v2, v0, &local_pos);
                                d2 = Vec3_DistanceSq(&tmp_c, &local_pos);

                                min_d_sq = d0;
                                closest_edge = tmp_a;
                                if ((d1 < min_d_sq) && (d1 < d2)) {
                                    min_d_sq = d1;
                                    closest_edge = tmp_b;
                                } else if ((d2 < min_d_sq) && (d2 < d1)) {
                                    min_d_sq = d2;
                                    closest_edge = tmp_c;
                                }

                                if (radius_sq <= min_d_sq) {
                                    continue;
                                }
                                push_factor = (f32)(1.0 - (f64)(Math_SqrtfSafe(min_d_sq) / radius));
                                push_delta.x = push_factor * (local_pos.x - closest_edge.x);
                                push_delta.y = push_factor * (local_pos.y - closest_edge.y);
                                push_delta.z = push_factor * (local_pos.z - closest_edge.z);
                            }

                            local_pos.x += push_delta.x;
                            local_pos.y += push_delta.y;
                            local_pos.z += push_delta.z;
                            Math_Matrix3x3TransformVec3InPlace(&fwd_mtx, &push_delta);
                            pos[0] += push_delta.x;
                            pos[1] += push_delta.y;
                            pos[2] += push_delta.z;
                            actor->state_flags |= (u32)step_flags;
                            hit_any = TRUE;
                        }
                    }
                }
            }
            actor = actor->next_in_room;
        }

        {
            void * rm_void = cur_room;
            prop = rm_void;
        }
        while (prop != NULL) {
            if (((prop->flags & 0x200U) != 0U) &&
                (((prop->flags_5C >> 23) & 0x20U) == 0U) &&
                Collision_TestBoundingSpheres(&prop->pos, pos, radius)) {
                RoomStaticPropDef * def = prop->prop_def;
                Vec3f local_pos;
                Vec3s rot_s16;
                Matrix3x3 inv_mtx;
                Matrix3x3 fwd_mtx;
                s32 i;
                Vec3f * v0;
                Vec3f * v1;
                Vec3f * v2;

                local_pos.x = pos[0] - prop->origin.x;
                local_pos.y = pos[1] - prop->origin.y;
                local_pos.z = pos[2] - prop->origin.z;

                rot_s16.x = (s16)(-prop->rot_rad.x * 651.8986f);
                rot_s16.y = (s16)(-prop->rot_rad.y * 651.8986f);
                rot_s16.z = (s16)(-prop->rot_rad.z * 651.8986f);
                Math_Matrix3x3FromEulerYXZInv(&rot_s16, &inv_mtx);

                rot_s16.x = (s16)(prop->rot_rad.x * 651.8986f);
                rot_s16.y = (s16)(prop->rot_rad.y * 651.8986f);
                rot_s16.z = (s16)(prop->rot_rad.z * 651.8986f);
                Math_Matrix3x3FromEulerZXY(&rot_s16, &fwd_mtx);

                Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &local_pos);

                if (Collision_CheckSphereAabbBounds(def, &local_pos, radius)) {
                    for (i = 0; i < def->tri_count; i++) {
                        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                        if (Collision_PushSphereOutOfTri(
                                &local_pos,
                                pos,
                                contact_out,
                                v0,
                                v1,
                                v2,
                                radius,
                                radius_sq,
                                0.0f,
                                FALSE,
                                &fwd_mtx,
                                TRUE)) {
                            if ((prop->flags_5C & 0x007E0000U) != 0U) {
                                if (out_ground != NULL) {
                                    *out_ground = (s32)((prop->flags_5C >> 17) & 0x3FU);
                                }
                                if (out_hit_room != NULL) {
                                    void * prop_void = prop;
                                    *out_hit_room = prop_void;
                                }
                            }
                            hit_any = TRUE;
                        }
                    }
                }
            }
            prop = prop->next;
        }

        cur_room = NULL;
        while (neighbor_cur != NULL) {
            WorldRoom * next_rm = neighbor_cur->room;
            if (next_rm->mesh_hdr->frame_stamp != stamp) {
                if (Collision_TestBoundingSpheres(&neighbor_cur->bounds_prop->pos, pos, radius)) {
                    cur_room = next_rm;
                    neighbor_cur = neighbor_cur->next;
                    break;
                }
            }
            neighbor_cur = neighbor_cur->next;
        }
    }

    return hit_any;
}

static s32 Collision_MoveSlideInternal(
    void * actor,
    void * start_room,
    void * start_pos,
    f32 * target_pos,
    void * out_pos,
    f32 radius,
    f32 step_height,
    f32 gravity,
    s32 move_flags,
    s32 * out_ground,
    void ** out_room,
    void ** out_hit_actor,
    s32 use_hit_zone_sep
) {
    WorldActor * mover = actor;
    WorldRoom * cur_room = start_room;
    WorldRoom * init_room = start_room;
    Vec3f * contact_out = out_pos;
    f32 radius_sq = radius * radius;
    u8 hit_any = FALSE;
    RoomNeighborNode * neighbor_cur;
    u16 stamp;

    (void)start_pos;
    (void)gravity;

    Level_SetCollisionHitActor(NULL);
    Level_SetCollisionSolidActor(NULL);

    if (cur_room == NULL) {
        return FALSE;
    }

    gCamera_RenderSceneForViewport_Counter++;
    stamp = gCamera_RenderSceneForViewport_Counter;
    neighbor_cur = cur_room->mesh_hdr->neighbor_rooms;

    while (cur_room != NULL) {
        WorldActor * other = cur_room->actors_head;
        PortalStaticProp * prop;

        cur_room->mesh_hdr->frame_stamp = stamp;

        while (other != NULL) {
            if ((other != mover) && ((other->flags_5C & 0x200U) != 0U)) {
                if ((other->flags_58 & 0x400U) != 0U) {
                    if (((mover->flags_58 & 0x400U) != 0U) &&
                        ((mover->flags_5C & 0x200U) != 0U) &&
                        (Math_Fabsf(target_pos[1] - other->pos.y) < 1.5f)) {
                        f32 dist_xz = Vec3_DistanceXZ(&other->pos, target_pos);
                        f32 min_sep = use_hit_zone_sep ? (radius + radius) : (f32)(((f64)radius * 0.75) * 2.0);

                        if (use_hit_zone_sep && (other->actor_type == 1)) {
                            ActorPoseState * other_pose = other->extra_state;
                            if ((other_pose->hit_zone_flags_88 & 0x01E00000U) == 0x00400000U) {
                                min_sep = (f32)(((f64)radius * 0.75) * 2.0);
                            }
                        }

                        if ((dist_xz < min_sep) && (dist_xz != 0.0f)) {
                            Vec3f push_xz;
                            f32 pen = min_sep - dist_xz;

                            push_xz.x = target_pos[0] - other->pos.x;
                            push_xz.y = 0.0f;
                            push_xz.z = target_pos[2] - other->pos.z;
                            Vec3_Normalize(&push_xz, &push_xz);

                            other->flags_58 |= 0x1U;
                            other->state_flags |= 0x01000000U;
                            target_pos[0] += push_xz.x * pen;
                            target_pos[2] += push_xz.z * pen;
                            hit_any = TRUE;
                        }
                    }
                } else if (Collision_TestActorSphere(other, target_pos, radius)) {
                    RoomStaticPropDef * def = other->prop_def;
                    Vec3s inv_rot;
                    Matrix3x3 inv_mtx;
                    Matrix3x3 fwd_mtx;
                    Vec3f local_pos;
                    s32 i;
                    Vec3f * v0;
                    Vec3f * v1;
                    Vec3f * v2;

                    inv_rot.x = (s16)(-other->rot.x);
                    inv_rot.y = (s16)(-other->rot.y);
                    inv_rot.z = (s16)(-other->rot.z);
                    Math_Matrix3x3FromEulerYXZ(&inv_rot, &inv_mtx);

                    {
                        Vec3s fwd_rot;
                        fwd_rot.x = (s16)other->rot.x;
                        fwd_rot.y = (s16)other->rot.y;
                        fwd_rot.z = (s16)other->rot.z;
                        Math_Matrix3x3FromEulerZYX(&fwd_rot, &fwd_mtx);
                    }

                    local_pos.x = target_pos[0] - other->pos.x;
                    local_pos.y = target_pos[1] - other->pos.y;
                    local_pos.z = target_pos[2] - other->pos.z;
                    Math_Matrix3x3TransformVec3InPlace(&inv_mtx, &local_pos);

                    if (Collision_CheckSphereAabbBounds(def, &local_pos, radius)) {
                        for (i = 0; i < def->tri_count; i++) {
                            Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                            if (Collision_PushSphereOutOfTri(
                                    &local_pos,
                                    target_pos,
                                    contact_out,
                                    v0,
                                    v1,
                                    v2,
                                    radius,
                                    radius_sq,
                                    step_height,
                                    TRUE,
                                    &fwd_mtx,
                                    TRUE)) {
                                Level_SetCollisionHitActor(other);
                                Level_SetCollisionSolidActor(other);
                                hit_any = TRUE;
                            }
                        }
                    }
                }
            }
            other = other->next_in_room;
        }

        {
            void * rm_void = cur_room;
            prop = rm_void;
        }
        while (prop != NULL) {
            if (((prop->flags & 0x200U) != 0U) &&
                (((prop->flags_5C >> 23) & 0x20U) == 0U) &&
                Collision_TestBoundingSpheres(&prop->pos, target_pos, radius)) {
                RoomStaticPropDef * def = prop->prop_def;
                Vec3f local_pos;
                Vec3s rot_s16;
                Matrix3x3 inv_mtx;
                Matrix3x3 fwd_mtx;
                s32 is_rotated = ((prop->flags_5C >> 23) & 0x2U) != 0U;
                s32 i;
                Vec3f * v0;
                Vec3f * v1;
                Vec3f * v2;

                local_pos.x = target_pos[0] - prop->origin.x;
                local_pos.y = target_pos[1] - prop->origin.y;
                local_pos.z = target_pos[2] - prop->origin.z;

                if (is_rotated) {
                    rot_s16.x = (s16)(-prop->rot_rad.x * 651.8986f);
                    rot_s16.y = (s16)(-prop->rot_rad.y * 651.8986f);
                    rot_s16.z = (s16)(-prop->rot_rad.z * 651.8986f);
                    Math_Matrix3x3FromEulerYXZInv(&rot_s16, &inv_mtx);

                    rot_s16.x = (s16)(prop->rot_rad.x * 651.8986f);
                    rot_s16.y = (s16)(prop->rot_rad.y * 651.8986f);
                    rot_s16.z = (s16)(prop->rot_rad.z * 651.8986f);
                    Math_Matrix3x3FromEulerZXY(&rot_s16, &fwd_mtx);

                    Math_Matrix3x3RotateVec3InPlace(&inv_mtx, &local_pos);
                }

                if (Collision_CheckSphereAabbBounds(def, &local_pos, radius)) {
                    for (i = 0; i < def->tri_count; i++) {
                        Collision_GetPropTriVertices(def, i, &v0, &v1, &v2);
                        if (Collision_PushSphereOutOfTri(
                                &local_pos,
                                target_pos,
                                contact_out,
                                v0,
                                v1,
                                v2,
                                radius,
                                radius_sq,
                                step_height,
                                TRUE,
                                &fwd_mtx,
                                is_rotated)) {
                            if ((prop->flags_5C & 0x007E0000U) != 0U) {
                                if (out_ground != NULL) {
                                    *out_ground = (s32)((prop->flags_5C >> 17) & 0x3FU);
                                }
                                if (out_room != NULL) {
                                    void * prop_void = prop;
                                    *out_room = prop_void;
                                }
                            }
                            hit_any = TRUE;
                        }
                    }
                }
            }
            prop = prop->next;
        }

        if (Level_GetCollisionHitActor() != NULL) {
            if (out_ground != NULL) {
                if ((Level_GetCollisionHitActor()->actor_type == 0xD) ||
                    (Level_GetCollisionHitActor()->actor_type == 0x3D) ||
                    (Level_GetCollisionHitActor()->actor_type == 0x53)) {
                    *out_ground = 0x20;
                } else if (Level_GetCollisionHitActor()->actor_type == 0xB) {
                    ActorPoseState * hit_pose = Level_GetCollisionHitActor()->extra_state;
                    if ((hit_pose->state_4A - 4U) < 2U) {
                        *out_ground = 0x10;
                    }
                }
            }
            if (out_hit_actor != NULL) {
                *out_hit_actor = Level_GetCollisionHitActor();
            }
            Level_GetCollisionHitActor()->state_flags |= (u32)move_flags;
            if (cur_room == init_room) {
                Level_GetCollisionHitActor()->state_flags |= 0x8U;
            } else {
                Level_GetCollisionHitActor()->state_flags &= ~0x8U;
            }
        }

        cur_room = NULL;
        while (neighbor_cur != NULL) {
            WorldRoom * next_rm = neighbor_cur->room;
            if (next_rm->mesh_hdr->frame_stamp != stamp) {
                if (Collision_TestBoundingSpheres(&neighbor_cur->bounds_prop->pos, target_pos, radius)) {
                    cur_room = next_rm;
                    neighbor_cur = neighbor_cur->next;
                    break;
                }
            }
            neighbor_cur = neighbor_cur->next;
        }
    }

    return hit_any;
}

s32 Collision_MoveActorWithCollision(
    void * actor,
    void * start_room,
    void * start_pos,
    f32 * target_pos,
    void * out_pos,
    f32 radius,
    f32 step_height,
    f32 gravity,
    s32 move_flags,
    s32 * out_ground,
    void ** out_room,
    void ** out_hit_actor
) {
    return Collision_MoveSlideInternal(
        actor, start_room, start_pos, target_pos, out_pos,
        radius, step_height, gravity, move_flags,
        out_ground, out_room, out_hit_actor, TRUE);
}

s32 Collision_SlideActorAgainstWorld(
    void * actor,
    void * start_room,
    void * start_pos,
    f32 * target_pos,
    void * out_pos,
    f32 radius,
    f32 step_height,
    f32 gravity,
    s32 move_flags,
    s32 * out_ground,
    void ** out_room,
    void ** out_hit_actor
) {
    return Collision_MoveSlideInternal(
        actor, start_room, start_pos, target_pos, out_pos,
        radius, step_height, gravity, move_flags,
        out_ground, out_room, out_hit_actor, FALSE);
}
