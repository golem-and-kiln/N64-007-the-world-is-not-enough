/* Modular unit input/room_lighting: Light_ComputeRoomProjBounds, Light_TestSphereInPlanes, Light_ResetRoomVisibility and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Light_ComputeRoomProjBounds(void *room, void *camera) {
    InputRoomNode *rm = room;
    InputLightCamera *cam = camera;
    InputRoomMeta *meta = rm->meta;
    Vec3f origin = Input_GetOriginVec3f();
    Vec3f p0;
    Vec3f p1;
    Vec3f p2;
    Vec3f p3;

    p0.x = meta->min_x / cam->fov_x;
    p0.y = meta->min_y / cam->fov_y;
    p0.z = 1.0f;
    p1.x = meta->max_x / cam->fov_x;
    p1.y = meta->min_y / cam->fov_y;
    p1.z = 1.0f;
    p2.x = meta->min_x / cam->fov_x;
    p2.y = meta->max_y / cam->fov_y;
    p2.z = 1.0f;
    p3.x = meta->max_x / cam->fov_x;
    p3.y = meta->max_y / cam->fov_y;
    p3.z = 1.0f;
    Vec3_ComputeTriangleNormal(&meta->planes[0], &origin, &p0, &p1);
    Vec3_ComputeTriangleNormal(&meta->planes[1], &origin, &p2, &p3);
    Vec3_ComputeTriangleNormal(&meta->planes[2], &origin, &p0, &p2);
    Vec3_ComputeTriangleNormal(&meta->planes[3], &origin, &p1, &p3);
}

s32 Light_TestSphereInPlanes(void *center, f32 radius, void *planes, void *actor) {
    Vec3f *pt = center;
    InputRoomNode *rm = planes;
    InputLightCamera *cam = actor;
    Vec3f local_pt;
    f32 scaled_r = radius * cam->pad_4C;
    f32 neg_r;

    local_pt.x = pt->x - cam->pos.x;
    local_pt.y = pt->y - cam->pos.y;
    local_pt.z = pt->z - cam->pos.z;
    Math_Matrix3x3TransformVec3InPlace(cam->inv_mat, &local_pt);
    if (gCamera_RenderSceneForViewport_Value < (local_pt.z - scaled_r) || (local_pt.z + scaled_r) < 0.2f) {
        return 0;
    }
    neg_r = -scaled_r;
    if (Plane_SignedDistance(&local_pt.x, &rm->meta->planes[0]) < neg_r) {
        return 0;
    }
    if (scaled_r < Plane_SignedDistance(&local_pt.x, &rm->meta->planes[1])) {
        return 0;
    }
    if (scaled_r < Plane_SignedDistance(&local_pt.x, &rm->meta->planes[2])) {
        return 0;
    }
    if (Plane_SignedDistance(&local_pt.x, &rm->meta->planes[3]) < neg_r) {
        return 0;
    }
    if (scaled_r > 0.5f) {
        f32 view_z = (cam->forward_dir.x * pt->x) + (cam->forward_dir.y * pt->y) + (cam->forward_dir.z * pt->z) + cam->forward_dist;
        f32 screen_size = Math_Fabsf((((cam->fov_x / view_z) * scaled_r) + ((cam->fov_y / view_z) * scaled_r)) * 0.5f);

        if (screen_size < 2.0f) {
            return 0;
        }
    }
    return 1;
}

void Light_ResetRoomVisibility(void *unused_param) {
    InputLightCamera *cam = unused_param;
    InputRoomNode *room = Input_GetActiveLightRoomHead();

    while (room != NULL) {
        room->meta->light_intensity = 0.0f;
        room = room->active_next;
    }
    Input_SetActiveLightCamera(cam);
    gLight_UpdateRoomLighting_Flag = 0;
    Math_SetGlobalMatrix(cam->inv_mat);
    Math_SetGlobalTranslation(cam->inv_mat);
    gLight_UpdateRoomLighting_State = 0;
    gCamera_RenderSceneForViewport_Counter++;
}

void Light_UpdateRoomLighting(void **room_list, f32 *view_pos) {
    InputRoomNode *room = (OpaquePtr)(room_list);
    InputRoomBoundsRect *in_bounds = (OpaquePtr)(view_pos);
    InputRoomNode *queued_rooms[32];
    InputRoomBoundsRect portal_bounds;
    s32 queued_count = 0;
    InputLightCamera *cam = Input_GetActiveLightCamera();
    InputRoomNode **visited_rooms = Input_GetVisitedRooms();
    InputRoomBoundsRect *visited_bounds = Input_GetVisitedRoomBounds();
    InputRoomPortal *portal;
    s32 depth;

    gLight_UpdateRoomLighting_Counter++;
    if (gLight_UpdateRoomLighting_Flag == 0U) {
        InputRoomActor *act = room->actors;

        while (act != NULL) {
            if ((act->flags & 0x20000U) != 0U && (act->flags & 0x800U) == 0U) {
                InputRoomActor *prev_head = Input_GetVisibleActorHead();

                act->flags |= 0x800U;
                Input_SetVisibleActorHead(act);
                act->active_next = prev_head;
            }
            act = act->next;
        }
    }
    depth = (s32)gLight_UpdateRoomLighting_Flag + 1;
    gLight_UpdateRoomLighting_Flag = (u32)depth;
    if (depth >= 0x40 || room == NULL || gLight_UpdateRoomLighting_State == 0x40U) {
        return;
    }
    visited_rooms[gLight_UpdateRoomLighting_State] = room;
    visited_bounds[gLight_UpdateRoomLighting_State] = *in_bounds;
    gLight_UpdateRoomLighting_State++;
    portal = room->meta->portals;
    while (portal != NULL) {
        InputRoomActor *target_act = portal->target_room->actors;
        f32 cam_dist;

        while (target_act != NULL) {
            if ((target_act->flags & 0x20000U) != 0U && (target_act->flags & 0x800U) == 0U) {
                InputRoomActor *prev_head = Input_GetVisibleActorHead();

                target_act->flags |= 0x800U;
                Input_SetVisibleActorHead(target_act);
                target_act->active_next = prev_head;
            }
            target_act = target_act->next;
        }
        cam_dist = (cam->pos.x * portal->plane.a)
            + (cam->pos.y * portal->plane.b)
            + (cam->pos.z * portal->plane.c)
            + portal->plane.d;
        gLight_UpdateRoomLighting_Value = cam_dist;
        if (cam_dist > -0.2f) {
            InputPortalActor *portal_actor = portal->actor;
            s32 allow_portal = 1;

            if (portal_actor != NULL) {
                if ((portal_actor->render_flags & 0x800U) == 0U) {
                    InputRoomActor *as_room_act = (OpaquePtr)(portal_actor);
                    InputRoomActor *prev_head = Input_GetVisibleActorHead();

                    portal_actor->render_flags |= 0x800U;
                    Input_SetVisibleActorHead(as_room_act);
                    as_room_act->active_next = prev_head;
                }
                if (portal_actor->state_code == 0) {
                    allow_portal = 0;
                }
            }
            if (allow_portal != 0) {
                InputPortalGeom *geom = portal->geom_wrapper->geom;
                u8 has_clipped_tri = 0;

                portal_bounds.min_x = cam->min_x;
                portal_bounds.max_x = cam->max_x;
                portal_bounds.min_y = cam->min_y;
                portal_bounds.max_y = cam->max_y;
                if (gLight_UpdateRoomLighting_Value < 0.4f) {
                    portal_bounds = *in_bounds;
                    has_clipped_tri = 1;
                } else {
                    InputTransformProbe *probe = Input_GetGlobalTransformProbe();
                    InputClippedVertex *tri_verts = Input_GetPortalTriVerts();
                    InputClippedVertex *clip_scratch = Input_GetPortalClipScratch();
                    s32 tri_idx;

                    for (tri_idx = 0; tri_idx < (s32)geom->tri_count; tri_idx++) {
                        u16 i0;
                        u16 i1;
                        u16 i2;
                        s32 clipped_count;

                        if ((geom->flags & 4U) != 0U) {
                            InputPortalWideTri *wide_tris = geom->indices;
                            i0 = wide_tris[tri_idx].i0;
                            i1 = wide_tris[tri_idx].i1;
                            i2 = wide_tris[tri_idx].i2;
                        } else {
                            InputPortalQuadTri *byte_tris = geom->indices;
                            i0 = byte_tris[tri_idx].i0;
                            i1 = byte_tris[tri_idx].i1;
                            i2 = byte_tris[tri_idx].i2;
                        }
                        probe->in_pos = geom->vertices[i0];
                        Math_TransformGlobalPoint();
                        tri_verts[0].pos = probe->out_pos;
                        probe->in_pos = geom->vertices[i1];
                        Math_TransformGlobalPoint();
                        tri_verts[1].pos = probe->out_pos;
                        probe->in_pos = geom->vertices[i2];
                        Math_TransformGlobalPoint();
                        tri_verts[2].pos = probe->out_pos;
                        clipped_count = HudText_FormatWrappedText(clip_scratch, tri_verts, 3);
                        if (clipped_count > 0) {
                            s32 v;
                            s32 rect_count;

                            for (v = 0; v < clipped_count; v++) {
                                f32 vz = clip_scratch[v].pos.z;
                                Vec2_Scale(&clip_scratch[v], cam->fov_x / vz, cam->fov_y / vz);
                            }
                            HudText_SetLayoutBounds(in_bounds->min_x, in_bounds->min_y, in_bounds->max_x, in_bounds->max_y);
                            rect_count = HudText_FormatCenteredText(clip_scratch, clip_scratch, (s16)clipped_count);
                            if (rect_count > 0) {
                                for (v = 0; v < rect_count; v++) {
                                    f32 vx = clip_scratch[v].pos.x;
                                    f32 vy = clip_scratch[v].pos.y;

                                    if (vx < portal_bounds.min_x) {
                                        portal_bounds.min_x = vx;
                                    }
                                    if (portal_bounds.max_x < vx) {
                                        portal_bounds.max_x = vx;
                                    }
                                    if (vy < portal_bounds.min_y) {
                                        portal_bounds.min_y = vy;
                                    }
                                    if (portal_bounds.max_y < vy) {
                                        portal_bounds.max_y = vy;
                                    }
                                }
                                has_clipped_tri = 1;
                            }
                        }
                    }
                }
                if (has_clipped_tri == 1
                    && (portal_bounds.max_x - portal_bounds.min_x) > 0.0f
                    && (portal_bounds.max_y - portal_bounds.min_y) > 0.0f) {
                    InputClippedVertex *tri_verts = Input_GetPortalTriVerts();
                    InputRoomNode *target_room = portal->target_room;
                    InputRoomMeta *target_meta = target_room->meta;
                    f32 max_z = tri_verts[0].pos.z;
                    s32 v;

                    for (v = 1; v < 4; v++) {
                        if (max_z < tri_verts[v].pos.z) {
                            max_z = tri_verts[v].pos.z;
                        }
                    }
                    if (target_meta->light_intensity < max_z) {
                        target_meta->light_intensity = max_z;
                    }
                    if (target_meta->frame_stamp != gCamera_RenderSceneForViewport_Counter) {
                        target_meta->frame_stamp = gCamera_RenderSceneForViewport_Counter;
                        target_meta->min_x = portal_bounds.min_x;
                        target_meta->max_x = portal_bounds.max_x;
                        target_meta->min_y = portal_bounds.min_y;
                        target_meta->max_y = portal_bounds.max_y;
                        target_meta->visit_stamp = (u16)gLight_UpdateRoomLighting_Counter;
                        queued_rooms[queued_count++] = target_room;
                    } else {
                        s32 expanded = 0;

                        if (portal_bounds.min_x < target_meta->min_x) {
                            target_meta->min_x = portal_bounds.min_x;
                            expanded = 1;
                        }
                        if (portal_bounds.min_y < target_meta->min_y) {
                            target_meta->min_y = portal_bounds.min_y;
                            expanded = 1;
                        }
                        if (target_meta->max_x < portal_bounds.max_x) {
                            target_meta->max_x = portal_bounds.max_x;
                            expanded = 1;
                        }
                        if (target_meta->max_y < portal_bounds.max_y) {
                            target_meta->max_y = portal_bounds.max_y;
                            expanded = 1;
                        }
                        if (target_meta->visit_stamp != (u16)gLight_UpdateRoomLighting_Counter) {
                            target_meta->visit_stamp = (u16)gLight_UpdateRoomLighting_Counter;
                            if (expanded != 0) {
                                queued_rooms[queued_count++] = target_room;
                            }
                        }
                    }
                }
            }
        }
        portal = portal->next;
    }

    {
        s32 q;

        for (q = 0; q < queued_count; q++) {
            InputRoomMeta *child_meta = queued_rooms[q]->meta;
            InputRoomBoundsRect child_bounds;

            child_bounds.min_x = child_meta->min_x;
            child_bounds.max_x = child_meta->max_x;
            child_bounds.min_y = child_meta->min_y;
            child_bounds.max_y = child_meta->max_y;
            Light_UpdateRoomLighting((OpaquePtr)(queued_rooms[q]), &child_bounds.min_x);
        }
    }
}

void Light_ClearRoomLightLists(void) {
    InputRoomNode **visited_rooms = Input_GetVisitedRooms();
    InputRoomBoundsRect *visited_bounds = Input_GetVisitedRoomBounds();
    u16 new_stamp = (u16)(gCamera_RenderSceneForViewport_Counter + 1U);
    u32 i;

    gCamera_RenderSceneForViewport_Counter = new_stamp;
    for (i = 0; i < gLight_UpdateRoomLighting_State; i++) {
        InputRoomNode *room = visited_rooms[i];
        InputRoomMeta *meta = room->meta;
        InputRoomBoundsRect *bounds = &visited_bounds[i];

        if (meta->frame_stamp != new_stamp) {
            InputRoomNode *cur = Input_GetActiveLightRoomHead();
            InputRoomNode *prev = NULL;

            meta->frame_stamp = new_stamp;
            meta->min_x = bounds->min_x;
            meta->min_y = bounds->min_y;
            meta->max_x = bounds->max_x;
            meta->max_y = bounds->max_y;
            while (cur != NULL && !(meta->light_intensity < cur->meta->light_intensity)) {
                prev = cur;
                cur = cur->active_next;
            }
            room->active_next = cur;
            if (prev != NULL) {
                prev->active_next = room;
            } else {
                Input_SetActiveLightRoomHead(room);
            }
        } else {
            if (bounds->min_x < meta->min_x) {
                meta->min_x = bounds->min_x;
            }
            if (bounds->min_y < meta->min_y) {
                meta->min_y = bounds->min_y;
            }
            if (meta->max_x < bounds->max_x) {
                meta->max_x = bounds->max_x;
            }
            if (meta->max_y < bounds->max_y) {
                meta->max_y = bounds->max_y;
            }
        }
    }
}

s32 Light_CollectAffectingLights(void *room_list, void *pos, void *out_lights, void *out_dirs, s32 *out_colors, s32 max_lights, s32 mask, s32 room_id, s32 flags) {
    Vec3f *start_in = room_list;
    Vec3f *end_in = pos;
    InputRoomNode *cur_room = out_lights;
    Vec3f *out_hit = out_dirs;
    s32 *out_kind = out_colors;
    Vec3f room_hit;
    Vec3f actor_hit;
    Vec3f cur_start = *start_in;
    Vec3f cur_end = *end_in;
    Vec3f dir;
    Vec3f step_pos;
    f32 best_dist = 65536.0f;
    s32 hit_kind = INPUT_LIGHT_HIT_NONE;

    gCamera_RenderSceneForViewport_Counter++;
    actor_hit.x = 0.0f;
    if (cur_room == NULL) {
        *out_hit = *start_in;
        return 0;
    }
    while (TRUE) {
        f32 seg_len;
        InputRoomPortal *portal;

        dir.x = cur_end.x - cur_start.x;
        dir.y = cur_end.y - cur_start.y;
        dir.z = cur_end.z - cur_start.z;
        seg_len = Vec3_Normalize(&dir, &dir);
        {
            InputCutsceneActor *as_actor = (OpaquePtr)(cur_room);

            if ((s32)as_actor->flags == 0x46) {
                if ((Collision_SweepRoomGeometry(&Collision_IntersectSegmentTriangle, cur_room, &cur_start.x, &dir.x, &room_hit, seg_len, (OpaquePtr)(uintptr_t)(u32)(max_lights), (u8)(s8)room_id, flags) & 0xFF) != 0) {
                    best_dist = Vec3_Distance(&cur_start, &room_hit);
                    hit_kind = INPUT_LIGHT_HIT_ROOM;
                }
                if (mask != 0
                    && Collision_TestSegmentActorMesh((OpaquePtr)(cur_room), &cur_start, &cur_end.x, mask, &actor_hit, 0, 0, flags) != NULL
                    && (hit_kind != INPUT_LIGHT_HIT_ROOM || Vec3_Distance(&cur_start, &actor_hit) < best_dist)) {
                    hit_kind = INPUT_LIGHT_HIT_ACTOR;
                }
                switch ((InputLightHitKind)hit_kind) {
                case INPUT_LIGHT_HIT_ROOM:
                    *out_hit = room_hit;
                    break;
                case INPUT_LIGHT_HIT_ACTOR:
                    *out_hit = actor_hit;
                    break;
                case INPUT_LIGHT_HIT_NONE:
                default:
                    break;
                }
                if (out_kind != NULL) {
                    *out_kind = hit_kind;
                }
                return 0;
            }
        }
        portal = Collision_StepRoomAndMesh(cur_room, &cur_start, &cur_end, &step_pos);
        cur_room = NULL;
        if (portal != NULL) {
            cur_start = step_pos;
            cur_room = portal->target_room;
        }
        if (cur_room == NULL) {
            return 1;
        }
    }
    return 0;
}

void Light_MarkDynamicRooms(void **room_list) {
    InputRoomNode *room = (OpaquePtr)(room_list);
    InputRoomActor *act;

    if (room == NULL) {
        return;
    }
    act = room->actors;
    while (act != NULL) {
        if ((act->flags & 0x20000U) != 0U && (act->flags & 0x800U) == 0U) {
            InputRoomActor *prev_head = Input_GetVisibleActorHead();

            act->flags |= 0x800U;
            Input_SetVisibleActorHead(act);
            act->active_next = prev_head;
        }
        act = act->next;
    }
}

void Light_RegisterDynamicSource(s32 light_type, void **light_obj, void *color) {
    InputRoomNode *seed_room = (OpaquePtr)(light_obj);
    InputRoomBoundsRect *bounds = color;
    InputRoomMeta *seed_meta = seed_room->meta;
    InputRoomNode *room_iter = Input_GetDefaultRoomHead();

    seed_room->active_next = NULL;
    Input_SetActiveLightRoomHead(seed_room);
    seed_meta->min_x = bounds->min_x;
    seed_meta->max_x = bounds->max_x;
    seed_meta->min_y = bounds->min_y;
    seed_meta->max_y = bounds->max_y;
    gCamera_RenderSceneForViewport_Counter++;
    Light_MarkDynamicRooms(light_obj);
    while (room_iter != NULL) {
        if (room_iter != seed_room
            && room_iter->meta != NULL
            && (Vec3_DistanceApprox((OpaquePtr)(uintptr_t)(u32)(light_type), &room_iter->center) - room_iter->radius) < 15.0f
            && room_iter->meta->frame_stamp != gCamera_RenderSceneForViewport_Counter) {
            InputRoomNode *prev_head = Input_GetActiveLightRoomHead();
            InputRoomMeta *meta = room_iter->meta;

            Input_SetActiveLightRoomHead(room_iter);
            room_iter->active_next = prev_head;
            meta->min_x = bounds->min_x;
            meta->max_x = bounds->max_x;
            meta->min_y = bounds->min_y;
            meta->max_y = bounds->max_y;
            meta->frame_stamp = gCamera_RenderSceneForViewport_Counter;
            Light_MarkDynamicRooms((OpaquePtr)(room_iter));
        }
        room_iter = room_iter->list_next;
    }
}
