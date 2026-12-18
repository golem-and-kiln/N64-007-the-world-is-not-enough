/* Modular unit render/world_rooms: WorldRoom_LinkPortals, WorldRoom_LinkDoorActors, WorldRoom_CheckPortalOverlap and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"

void WorldRoom_LinkPortals(void * room_list) {
    RenderVisualComponent *room_a = Render_PtrAsVisual(room_list);
    RenderVisualComponent *list_head = room_a;

    while (room_a != NULL) {
        if (room_a->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) {
            RenderVisualComponent *room_b = room_a->sibling_or_room;
            while (room_b != NULL) {
                if ((room_b->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) &&
                    (Vec3_Distance(&room_a->sphere_center, &room_b->sphere_center) <
                     (room_a->sphere_radius + room_b->sphere_radius))) {
                    RenderVisualComponent *portal = list_head;
                    while (portal != NULL) {
                        u16 ptype = portal->hdr.parts.node_type;
                        Vec3f *portal_center = &portal->sphere_center;
                        if (((ptype == MODEL_ENTITY_INTERACT_1E) || (ptype == MODEL_ENTITY_INTERACT_84) ||
                             (ptype == MODEL_ENTITY_INTERACT_88)) &&
                            ((WorldRoom_ContainsPointExpanded(portal_center, room_a, 1.0f) & 0xFF) != 0) &&
                            ((WorldRoom_ContainsPointExpanded(portal_center, room_b, 1.0f) & 0xFF) != 0) &&
                            ((WorldRoom_CheckPortalOverlap(portal, room_a) & 0xFF) != 0) &&
                            ((WorldRoom_CheckPortalOverlap(portal, room_b) & 0xFF) != 0)) {
                            RenderPortalLink *link_a;
                            RenderPortalLink *link_b;

                            room_a->ext->portal_links = RoomPortal_AllocLinkNode(room_a->ext->portal_links);
                            link_a = room_a->ext->portal_links;
                            link_a->portal_id_a = portal->aux_54.bytes.param_54;
                            link_a->portal_id_b = portal->aux_54.bytes.param_55;
                            link_a->door_visual = portal;
                            link_a->target_room = room_b;
                            link_a->portal_flags = (u16)((portal->hdr.flags_raw >> 2) & 0x3FFFU);
                            WorldRoom_TraceNextRoom(portal, room_a, room_b, &link_a->plane.nx, &link_a->plane.d);

                            room_b->ext->portal_links = RoomPortal_AllocLinkNode(room_b->ext->portal_links);
                            link_b = room_b->ext->portal_links;
                            link_b->portal_id_a = portal->aux_54.bytes.param_54;
                            link_b->portal_id_b = portal->aux_54.bytes.param_55;
                            link_b->door_visual = portal;
                            link_b->target_room = room_a;
                            link_b->portal_flags = (u16)(((portal->hdr.flags_raw >> 2) & 0x3FFFU) & 0xF7FFU);
                            link_b->plane.nx = -link_a->plane.nx;
                            link_b->plane.ny = -link_a->plane.ny;
                            link_b->plane.nz = -link_a->plane.nz;
                            link_b->plane.d = -link_a->plane.d;
                            link_a->pair_link = link_b;
                            link_b->pair_link = link_a;

                            if ((((room_a->hdr.flags_raw >> 2) & 0x200U) != 0U) ||
                                (((room_b->hdr.flags_raw >> 2) & 0x200U) != 0U)) {
                                RenderModelMeshDef *portal_mesh = portal->mesh_def;
                                Vec3f *verts = portal_mesh->vtx_positions;
                                u16 vtx_count = portal_mesh->vertex_count;
                                f32 min_y = verts[0].y;
                                f32 max_y = min_y;
                                u32 i;
                                for (i = 0; i < vtx_count; i++) {
                                    f32 vy = verts[i].y;
                                    if (max_y < vy) {
                                        max_y = vy;
                                    }
                                    if (vy < min_y) {
                                        min_y = vy;
                                    }
                                }
                                if (max_y != min_y) {
                                    f32 room_floor = room_a->mesh_def->bounds_min[2];
                                    f32 snapped_y = room_floor - (max_y - room_floor);
                                    for (i = 0; i < vtx_count; i++) {
                                        if ((Math_IsWithinTolerance(verts[i].y, min_y, 0.1f) & 0xFF) != 0) {
                                            verts[i].y = snapped_y;
                                        }
                                    }
                                }
                            }
                        }
                        portal = portal->sibling_or_room;
                    }
                }
                room_b = room_b->sibling_or_room;
            }
        }
        room_a = room_a->sibling_or_room;
    }
}

void WorldRoom_LinkDoorActors(void * door_list, void * actor_list) {
    RenderActorNode *actor = Render_PtrAsActorNode(actor_list);

    while (actor != NULL) {
        if ((actor->actor_type == 0xBU) && (actor->actor_def != NULL)) {
            u8 subtype = Render_PtrAsU8(actor->actor_def)[0x4A];
            if ((subtype == 4U) || (subtype == 0xAU) || (subtype == 0xCU)) {
                RenderVisualComponent *room = actor->base.ext != NULL ? Render_PtrAsVisual(actor->base.ext) : NULL;
                RenderPortalLink *best_link = NULL;
                f32 best_dist = 65536.0f;

                if ((room != NULL) && (room->ext != NULL)) {
                    RenderPortalLink *link = room->ext->portal_links;
                    while (link != NULL) {
                        if ((link->portal_flags & 0x1000U) == 0U) {
                            Vec3s rot_s16;
                            RenderMatrix3x3f mtx;
                            Vec3f center;
                            RenderModelMeshDef *mesh_bounds = Render_PtrAsMeshDef(actor->mesh_bounds);
                            f32 dist;

                            rot_s16.x = (s16)(s32)actor->base.sphere_center.x;
                            rot_s16.y = (s16)(s32)actor->base.sphere_center.y;
                            rot_s16.z = (s16)(s32)actor->base.sphere_center.z;
                            Math_Matrix3x3FromEulerZYX(&rot_s16, &mtx);
                            center.x = (mesh_bounds->bounds_min[0] + mesh_bounds->bounds_min[1]) * 0.5f;
                            center.y = (mesh_bounds->bounds_min[2] + mesh_bounds->bounds_max[0]) * 0.5f;
                            center.z = (mesh_bounds->bounds_max[1] + mesh_bounds->bounds_max[2]) * 0.5f;
                            Math_Matrix3x3TransformVec3InPlace(&mtx, &center);
                            Vec3_Add(&center, &actor->base.pos, &center);
                            dist = Vec3_DistanceApprox(&center, &link->door_visual->sphere_center);
                            if (dist < best_dist) {
                                best_dist = dist;
                                best_link = link;
                            }
                        }
                        link = link->next;
                    }
                }

                if (best_link != NULL) {
                    RenderVisualComponent *cursor = Render_PtrAsVisual(door_list);
                    while (cursor != NULL) {
                        if (cursor->ext != NULL) {
                            RenderPortalLink *link = cursor->ext->portal_links;
                            while (link != NULL) {
                                if (best_link->door_visual == link->door_visual) {
                                    link->actor_link = (u32)(uintptr_t)actor;
                                }
                                link = link->next;
                            }
                        }
                        cursor = cursor->sibling_or_room;
                    }
                }
            }
        }
        actor = Render_PtrAsActorNode(actor->base.sibling_or_room);
    }
}

s32 WorldRoom_CheckPortalOverlap(void * room_a, void * room_b) {
    RenderModelMeshDef *mesh_a = Render_PtrAsVisual(room_a)->mesh_def;
    RenderModelMeshDef *mesh_b = Render_PtrAsVisual(room_b)->mesh_def;
    Vec3f *verts_a = mesh_a->vtx_positions;
    Vec3f *verts_b = mesh_b->vtx_positions;
    u16 count_a = mesh_a->vertex_count;
    u16 count_b = mesh_b->vertex_count;
    s32 matched = 0;
    s32 i;

    for (i = 0; i < (s32)count_a; i++) {
        u16 j;
        for (j = 0; j < count_b; j++) {
            if ((verts_a[i].x == verts_b[j].x) &&
                (verts_a[i].y == verts_b[j].y) &&
                (verts_a[i].z == verts_b[j].z)) {
                matched++;
                if (matched == (s32)count_a) {
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

s32 WorldRoom_ContainsPoint(f32 * point, void * room) {
    RenderModelMeshDef *mesh = Render_PtrAsVisual(room)->mesh_def;
    f32 px = point[0];
    f32 py;
    f32 pz;

    if ((px < mesh->bounds_min[0]) || (mesh->bounds_min[1] < px)) {
        return 0;
    }
    py = point[1];
    if ((py < mesh->bounds_min[2]) || (mesh->bounds_max[0] < py)) {
        return 0;
    }
    pz = point[2];
    if ((pz < mesh->bounds_max[1]) || (mesh->bounds_max[2] < pz)) {
        return 0;
    }
    return 1;
}

s32 WorldRoom_ContainsActorPos(void * actor_pos, void * room) {
    Vec3f *pt = Render_PtrAsVec3f(actor_pos);
    RenderModelMeshDef *mesh = Render_PtrAsVisual(room)->mesh_def;

    if ((pt->x < mesh->bounds_min[0]) || (mesh->bounds_min[1] < pt->x)) {
        return 0;
    }
    if ((pt->z < mesh->bounds_max[1]) || (mesh->bounds_max[2] < pt->z)) {
        return 0;
    }
    return 1;
}

s32 WorldRoom_ContainsPointExpanded(void * point, void * room, f32 margin) {
    Vec3f *pt = Render_PtrAsVec3f(point);
    RenderModelMeshDef *mesh = Render_PtrAsVisual(room)->mesh_def;

    if ((pt->x < (mesh->bounds_min[0] - margin)) || ((mesh->bounds_min[1] + margin) < pt->x)) {
        return 0;
    }
    if ((pt->y < (mesh->bounds_min[2] - margin)) || ((mesh->bounds_max[0] + margin) < pt->y)) {
        return 0;
    }
    if ((pt->z < (mesh->bounds_max[1] - margin)) || ((mesh->bounds_max[2] + margin) < pt->z)) {
        return 0;
    }
    return 1;
}

void * WorldRoom_FindContainingPoint(f32 * point) {
    RenderVisualComponent *room = Render_GetScratchWorldRoot()->room_list;
    RenderVisualComponent *best_room = NULL;
    RenderVisualComponent *fallback_room = NULL;
    f32 best_radius = 65536.0f;

    while (room != NULL) {
        if (room->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) {
            RenderModelMeshDef *mesh = room->mesh_def;
            f32 px = point[0];
            if (mesh->bounds_min[0] <= px) {
                f32 py = point[1];
                if (mesh->bounds_min[2] <= py) {
                    f32 pz = point[2];
                    if ((mesh->bounds_max[1] <= pz) &&
                        (px <= mesh->bounds_min[1]) &&
                        (py <= mesh->bounds_max[0]) &&
                        (pz <= mesh->bounds_max[2])) {
                        Vec3f ray_up = *(const Vec3f *)&gWorldRoom_TraceNextRoom_VecBuf_1;
                        Vec3f ray_down = *(const Vec3f *)&gWorldRoom_TraceNextRoom_VecBuf_2;
                        Vec3f hit_pos;
                        fallback_room = room;
                        if ((room->sphere_radius < best_radius) &&
                            (((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, point, &ray_up.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) ||
                             ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, point, &ray_down.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0))) {
                            best_room = room;
                            best_radius = room->sphere_radius;
                        }
                    }
                }
            }
        }
        room = room->sibling_or_room;
    }

    if (best_room != NULL) {
        return best_room;
    }
    return fallback_room;
}

s32 WorldRoom_TraceNextRoom(void * actor, void * start_room, void * end_pos, f32 * out_hit_pos, f32 * out_normal) {
    RenderVisualComponent *portal = Render_PtrAsVisual(actor);
    RenderVisualComponent *room_a = Render_PtrAsVisual(start_room);
    RenderVisualComponent *room_b = Render_PtrAsVisual(end_pos);
    RenderModelMeshDef *portal_mesh = portal->mesh_def;
    Vec3f center = portal->sphere_center;
    Vec3f probe;
    Vec3f hit_pos;
    RenderPlane4f plane;
    Vec3f neg_normal;
    u16 idx0;
    u16 idx1;
    u16 idx2;
    Vec3f *verts;
    Vec3f up_vec;
    Vec3f down_vec;
    s32 in_a;
    s32 in_b;

    if ((portal_mesh->flags_48 & 4U) != 0U) {
        u16 *tris16 = Render_PtrAsU16(portal_mesh->tri_indices);
        idx0 = tris16[0];
        idx1 = tris16[1];
        idx2 = tris16[2];
    } else {
        u8 *tris8 = Render_PtrAsU8(portal_mesh->tri_indices);
        idx0 = tris8[0];
        idx1 = tris8[1];
        idx2 = tris8[2];
    }

    verts = portal_mesh->vtx_positions;
    Vec3_ComputeTriangleNormal(&plane, &verts[idx0], &verts[idx1], &verts[idx2]);
    out_hit_pos[0] = plane.nx;
    out_hit_pos[1] = plane.ny;
    out_hit_pos[2] = plane.nz;
    *out_normal = plane.d;

    probe.x = center.x + out_hit_pos[0];
    probe.y = center.y + out_hit_pos[1];
    probe.z = center.z + out_hit_pos[2];
    neg_normal.x = -out_hit_pos[0];
    neg_normal.y = -out_hit_pos[1];
    neg_normal.z = -out_hit_pos[2];

    if (portal->hdr.parts.node_type == MODEL_ENTITY_INTERACT_84) {
        if (((room_b->mesh_def->room_portal_word >> 4) & 0xFFFFU) < ((room_a->mesh_def->room_portal_word >> 4) & 0xFFFFU)) {
            out_hit_pos[0] = -out_hit_pos[0];
            out_hit_pos[1] = -out_hit_pos[1];
            out_hit_pos[2] = -out_hit_pos[2];
            *out_normal = -*out_normal;
            return 1;
        }
        out_hit_pos[0] = plane.nx;
        out_hit_pos[1] = plane.ny;
        out_hit_pos[2] = plane.nz;
        *out_normal = plane.d;
        return 1;
    }

    if (portal->hdr.parts.node_type == MODEL_ENTITY_INTERACT_88) {
        if (((room_a->mesh_def->room_portal_word >> 4) & 0xFFFFU) < ((room_b->mesh_def->room_portal_word >> 4) & 0xFFFFU)) {
            out_hit_pos[0] = -out_hit_pos[0];
            out_hit_pos[1] = -out_hit_pos[1];
            out_hit_pos[2] = -out_hit_pos[2];
            *out_normal = -*out_normal;
            return 1;
        }
        out_hit_pos[0] = plane.nx;
        out_hit_pos[1] = plane.ny;
        out_hit_pos[2] = plane.nz;
        *out_normal = plane.d;
        return 1;
    }

    up_vec = *(const Vec3f *)&gWorldRoom_TraceNextRoom_VecBuf_1;
    down_vec = *(const Vec3f *)&gWorldRoom_TraceNextRoom_VecBuf_2;
    out_hit_pos[0] = plane.nx;
    out_hit_pos[1] = plane.ny;
    out_hit_pos[2] = plane.nz;
    *out_normal = plane.d;

    if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &probe.x, &up_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
        f32 dist_a = probe.y - hit_pos.y;
        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &probe.x, &up_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
            f32 dist_b = probe.y - hit_pos.y;
            if (dist_a < dist_b) {
                out_hit_pos[0] = -out_hit_pos[0];
                out_hit_pos[1] = -out_hit_pos[1];
                out_hit_pos[2] = -out_hit_pos[2];
                *out_normal = -*out_normal;
                return 1;
            }
            out_hit_pos[0] = plane.nx;
            out_hit_pos[1] = plane.ny;
            out_hit_pos[2] = plane.nz;
            *out_normal = plane.d;
            return 1;
        }
    }

    if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &probe.x, &down_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
        f32 dist_a = probe.y - hit_pos.y;
        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &probe.x, &down_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
            f32 dist_b = probe.y - hit_pos.y;
            if (dist_a < dist_b) {
                out_hit_pos[0] = -out_hit_pos[0];
                out_hit_pos[1] = -out_hit_pos[1];
                out_hit_pos[2] = -out_hit_pos[2];
                *out_normal = -*out_normal;
                return 1;
            }
            out_hit_pos[0] = plane.nx;
            out_hit_pos[1] = plane.ny;
            out_hit_pos[2] = plane.nz;
            *out_normal = plane.d;
            return 1;
        }
    }

    if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &probe.x, &up_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
        s32 hit_room = gAi_HitTri;
        if (((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &probe.x, &down_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) &&
            (hit_room == gAi_HitTri)) {
            if (Render_S32AsPtr(hit_room) != room_a) {
                out_hit_pos[0] = -out_hit_pos[0];
                out_hit_pos[1] = -out_hit_pos[1];
                out_hit_pos[2] = -out_hit_pos[2];
                *out_normal = -*out_normal;
            }
            return 1;
        }
    }

    out_hit_pos[0] = -plane.nx;
    out_hit_pos[1] = -plane.ny;
    out_hit_pos[2] = -plane.nz;
    *out_normal = -plane.d;
    if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &probe.x, &up_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
        s32 hit_room = gAi_HitTri;
        if (((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &probe.x, &down_vec.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) &&
            (hit_room == gAi_HitTri)) {
            if (Render_S32AsPtr(hit_room) != room_b) {
                out_hit_pos[0] = -out_hit_pos[0];
                out_hit_pos[1] = -out_hit_pos[1];
                out_hit_pos[2] = -out_hit_pos[2];
                *out_normal = -*out_normal;
            }
            return 1;
        }
    }

    out_hit_pos[0] = plane.nx;
    out_hit_pos[1] = plane.ny;
    out_hit_pos[2] = plane.nz;
    *out_normal = plane.d;
    in_a = WorldRoom_ContainsPoint(&probe.x, room_a);
    in_b = WorldRoom_ContainsPoint(&probe.x, room_b);
    if ((in_a == 0) && (in_b == 0)) {
        out_hit_pos[0] = 0.0f;
        out_hit_pos[1] = 0.0f;
        out_hit_pos[2] = 0.0f;
        *out_normal = 0.0f;
    }
    if ((in_a != 0) && (in_b == 0)) {
        return 1;
    }
    if ((in_a == 0) && (in_b != 0)) {
        out_hit_pos[0] = -out_hit_pos[0];
        out_hit_pos[1] = -out_hit_pos[1];
        out_hit_pos[2] = -out_hit_pos[2];
        *out_normal = -*out_normal;
        return 1;
    }
    if ((in_a != 0) && (in_b != 0)) {
        out_hit_pos[0] = -out_hit_pos[0];
        out_hit_pos[1] = -out_hit_pos[1];
        out_hit_pos[2] = -out_hit_pos[2];
        *out_normal = -*out_normal;
        probe.x = center.x + out_hit_pos[0];
        probe.y = center.y + out_hit_pos[1];
        probe.z = center.z + out_hit_pos[2];
        in_a = WorldRoom_ContainsPoint(&probe.x, room_a);
        in_b = WorldRoom_ContainsPoint(&probe.x, room_b);
        if ((in_a != 0) && (in_b == 0)) {
            return 1;
        }
        if ((in_a == 0) && (in_b != 0)) {
            out_hit_pos[0] = -out_hit_pos[0];
            out_hit_pos[1] = -out_hit_pos[1];
            out_hit_pos[2] = -out_hit_pos[2];
            *out_normal = -*out_normal;
            return 1;
        }
    }

    if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &center.x, out_hit_pos, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) == 0) {
        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &center.x, out_hit_pos, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
            out_hit_pos[0] = -out_hit_pos[0];
            out_hit_pos[1] = -out_hit_pos[1];
            out_hit_pos[2] = -out_hit_pos[2];
            *out_normal = -*out_normal;
            return 1;
        }
        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_a, &center.x, &neg_normal.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
            out_hit_pos[0] = -out_hit_pos[0];
            out_hit_pos[1] = -out_hit_pos[1];
            out_hit_pos[2] = -out_hit_pos[2];
            *out_normal = -*out_normal;
            return 1;
        }
        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room_b, &center.x, &neg_normal.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
            out_hit_pos[0] = plane.nx;
            out_hit_pos[1] = plane.ny;
            out_hit_pos[2] = plane.nz;
            *out_normal = plane.d;
            return 1;
        }
        return 0;
    }

    out_hit_pos[0] = plane.nx;
    out_hit_pos[1] = plane.ny;
    out_hit_pos[2] = plane.nz;
    *out_normal = plane.d;
    return 1;
}

void * WorldRoom_FindByPortalId(s32 room_id, s32 portal_id, void * room_list) {
    RenderVisualComponent *room = Render_PtrAsVisual(room_list);

    while (room != NULL) {
        RenderModelMeshDef *mesh = room->mesh_def;
        if (mesh != NULL) {
            u32 word = mesh->room_portal_word;
            if (((s32)((word >> 4) & 0xFFFFU) == room_id) && ((s32)(word >> 20) == portal_id)) {
                return room;
            }
        }
        room = room->sibling_or_room;
    }
    return NULL;
}

void WorldRoom_CollectVisibleNeighbors(void * root_room) {
    RenderVisualComponent *node = Render_PtrAsVisual(root_room);

    while (node != NULL) {
        RenderVisualComponent *best_room = NULL;
        RenderVisualComponent *fallback_room = NULL;
        if (node->hdr.parts.node_type == MODEL_ENTITY_STATIC_PROP_18) {
            f32 best_radius = 65536.0f;
            f32 best_dist = 65536.0f;
            RenderVisualComponent *room = Render_PtrAsVisual(root_room);
            Vec3f *node_center = &node->sphere_center;

            while (room != NULL) {
                if (room->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) {
                    f32 node_radius = node->sphere_radius;
                    if ((node_radius <= room->sphere_radius) &&
                        ((Collision_TestBoundingSpheres(&room->sphere_center, node_center, node_radius) & 0xFF) != 0) &&
                        ((WorldRoom_ContainsPoint(&node_center->x, room) & 0xFF) != 0) &&
                        (node->sphere_radius <= room->sphere_radius)) {
                        Vec3f ray_up = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_1;
                        Vec3f ray_down = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_2;
                        Vec3f hit_pos;

                        if (room->sphere_radius < best_radius) {
                            fallback_room = room;
                            best_radius = room->sphere_radius;
                        }
                        if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, &node_center->x, &ray_down.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                            f32 dist = node_center->y - hit_pos.y;
                            if (dist < best_dist) {
                                best_dist = dist;
                                best_room = room;
                            }
                        } else if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, &node_center->x, &ray_up.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                            f32 dist = hit_pos.y - node_center->y;
                            if (dist < best_dist) {
                                best_dist = dist;
                                best_room = room;
                            }
                        }
                    }
                }
                room = room->sibling_or_room;
            }

            if (best_room != NULL) {
                if (((node->hdr.flags_raw >> 2) & 4U) != 0U) {
                    best_room->ext->floor_plane_y = node->pos.y;
                }
                node->owner_room = best_room;
                node->prop_next = best_room->prop_next;
                best_room->prop_next = node;
            } else if (fallback_room != NULL) {
                if (((node->hdr.flags_raw >> 2) & 4U) != 0U) {
                    fallback_room->ext->floor_plane_y = node->pos.y;
                }
                node->owner_room = fallback_room;
                node->prop_next = fallback_room->prop_next;
                fallback_room->prop_next = node;
            }
        }
        node = node->sibling_or_room;
    }
}

void WorldRoom_LinkActorNode(void * room_head, void * actor) {
    RenderVisualComponent *room = Render_PtrAsVisual(room_head);
    RenderVisualComponent *act = Render_PtrAsVisual(actor);
    RenderVisualComponent *next = room->next;

    if (next != NULL) {
        next->prev = act;
    }
    act->prev = room;
    act->next = room->next;
    room->next = act;
    room->prev = NULL;
    act->ext = Render_PtrAsExt(room);
}

s32 WorldRoom_AssignActorToRoom(void * room_list, void * actor, u8 snap_height) {
    RenderActorNode *act = Render_PtrAsActorNode(actor);
    RenderVisualComponent *room = Render_PtrAsVisual(room_list);
    RenderModelMeshDef *mesh_bounds = Render_PtrAsMeshDef(act->mesh_bounds);
    Vec3f test_pos;
    RenderVisualComponent *best_room = NULL;
    RenderVisualComponent *fallback_room = NULL;
    f32 best_dist = 65536.0f;
    f32 best_radius = 65536.0f;

    if (mesh_bounds != NULL) {
        Vec3s rot_s16;
        RenderMatrix3x3f mtx;
        test_pos.x = (mesh_bounds->bounds_min[0] + mesh_bounds->bounds_min[1]) * 0.5f;
        test_pos.y = (mesh_bounds->bounds_min[2] + mesh_bounds->bounds_max[0]) * 0.5f;
        test_pos.z = (mesh_bounds->bounds_max[1] + mesh_bounds->bounds_max[2]) * 0.5f;
        rot_s16.x = (s16)(s32)act->base.sphere_center.x;
        rot_s16.y = (s16)(s32)act->base.sphere_center.y;
        rot_s16.z = (s16)(s32)act->base.sphere_center.z;
        Math_Matrix3x3FromEulerZYX(&rot_s16, &mtx);
        Math_Matrix3x3TransformVec3InPlace(&mtx, &test_pos);
        test_pos.x += act->base.pos.x;
        test_pos.y += act->base.pos.y;
        test_pos.z += act->base.pos.z;
    } else {
        test_pos = act->base.pos;
    }

    while (room != NULL) {
        if ((room->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) &&
            ((Collision_TestBoundingSpheres(&room->sphere_center, &test_pos, 0.0f) & 0xFF) != 0) &&
            ((WorldRoom_ContainsPoint(&test_pos.x, room) & 0xFF) != 0)) {
            Vec3f ray_up = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_1;
            Vec3f ray_down = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_2;
            Vec3f hit_pos;

            if (room->sphere_radius < best_radius) {
                fallback_room = room;
                best_radius = room->sphere_radius;
            }
            if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, &test_pos.x, &ray_up.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                f32 dist = hit_pos.y - test_pos.y;
                if (dist < best_dist) {
                    best_room = room;
                    best_dist = dist;
                }
            } else if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, &test_pos.x, &ray_down.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                f32 dist = test_pos.y - hit_pos.y;
                if (dist < best_dist) {
                    best_room = room;
                    best_dist = dist;
                }
            }
        }
        room = room->sibling_or_room;
    }

    if (best_room != NULL) {
        WorldRoom_LinkActorNode(best_room, act);
        return 1;
    }
    if (fallback_room != NULL) {
        WorldRoom_LinkActorNode(fallback_room, act);
        return 1;
    }
    if ((snap_height & 0xFF) != 0) {
        act->base.motion_flags |= 1U;
    }
    return 0;
}

s32 WorldRoom_UpdateActorRoomMembership(void ** room_slot, f32 * actor_pos) {
    RenderVisualComponent *room = Render_PtrAsVisual(*room_slot);
    RenderVisualComponent *best_room = NULL;
    RenderVisualComponent *fallback_room = NULL;
    f32 best_dist = 65536.0f;
    f32 best_radius = 65536.0f;

    while (room != NULL) {
        if ((room->hdr.parts.node_type == MODEL_ENTITY_EXT_OBJ_46) &&
            ((Collision_TestBoundingSpheres(&room->sphere_center, actor_pos, 0.0f) & 0xFF) != 0) &&
            ((WorldRoom_ContainsActorPos(actor_pos, room) & 0xFF) != 0)) {
            Vec3f ray_up = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_1;
            Vec3f ray_down = *(const Vec3f *)&gWorldRoom_AssignActorToRoom_VecBuf_2;
            Vec3f hit_pos;

            if (room->sphere_radius < best_radius) {
                fallback_room = room;
                best_radius = room->sphere_radius;
            }
            if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, actor_pos, &ray_up.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                f32 dist = hit_pos.y - actor_pos[1];
                if (dist < best_dist) {
                    best_room = room;
                    best_dist = dist;
                }
            } else if ((Collision_SweepRoomGeometry(Collision_IntersectSegmentTriangleNoCull, room, actor_pos, &ray_down.x, &hit_pos, 256.0f, NULL, 1, 0) & 0xFF) != 0) {
                f32 dist = actor_pos[1] - hit_pos.y;
                if (dist < best_dist) {
                    best_room = room;
                    best_dist = dist;
                }
            }
        }
        room = room->sibling_or_room;
    }

    if (best_room != NULL) {
        return (s32)(uintptr_t)(best_room);
    }
    return (s32)(uintptr_t)(fallback_room);
}
