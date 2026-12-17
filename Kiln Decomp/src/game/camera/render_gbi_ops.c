/* Modular unit camera/render_gbi_ops: Render_DrawOpaqueWorldPass, Render_DrawForegroundOverlayActor, Render_DrawAlphaSortedPass and helpers. */

#include "game_api.h"
#include "camera/camera_and_gbi.h"

static void Render_EmitVisorCombineIfNeeded(CameraContext *cam);
static void Render_QueueOrDrawEntity(WorldEntity *entity, RoomNode *room, CameraContext *cam, s32 draw_reflection);

void Render_DrawOpaqueWorldPass(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();
    u8 env_r;
    u8 env_g;
    u8 env_b;
    f32 glow_scale;
    const f32 *flare_offsets = Camera_GetFlareOffsetTable();
    const f32 *flare_scales = Camera_GetFlareScaleTable();
    const u8 *flare_sprite_idx = Camera_GetFlareSpriteIndexTable();
    const u8 *flare_r = Camera_GetFlareRedTable();
    const u8 *flare_g = Camera_GetFlareGreenTable();
    const u8 *flare_b = Camera_GetFlareBlueTable();
    const u8 *anim_stamps = Camera_GetAnimStampTable();

    if (gRender_DrawFrameScene_Flag_3 != 2) {
        gRender_DrawFrameScene_Flag_3 = 2;
        Camera_BindSkyProjection();
    }
    if (gRender_DrawFrameScene_Flag_2 != 7) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 7;
        dl->hi = 0xDE000000U;
        dl->lo = (u32)(uintptr_t)(&gRender_DrawOpaqueWorldPass_Block);
    }
    if (gRender_DrawFrameScene_State_2 != 2) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 2;
        dl->hi = 0xFC419883U;
        dl->lo = 0xFF32FF7FU;
    }

    if (cam->flags & 1) {
        env_r = 0xFFU;
        env_g = 0xFFU;
        env_b = 0xFFU;
        glow_scale = Camera_RandomShakeScalar(0.05f) + 1.0f;
    } else if (cam->flags & 4) {
        return;
    } else {
        env_r = 0U;
        env_g = 0xFFU;
        env_b = 0U;
        glow_scale = Camera_RandomShakeScalar(0.1f) + 3.0f;
    }

    while (room != NULL) {
        RoomStaticProp *prop = room->static_props;

        while (prop != NULL) {
            if ((((u32)prop->flags >> 2) & 1U) &&
                ((prop->anim_slot == 0U) || (anim_stamps[prop->anim_slot] != prop->anim_stamp)) &&
                ((u8)Light_TestSphereInPlanes(&prop->pos, prop->cull_radius, room, cam) != 0U)) {
                Vec3f view_pos;

                Render_SetCycleType(cam, 2);
                Vec3_Sub(&prop->pos, &cam->render_pos, &view_pos);
                Math_Matrix3x3TransformVec3InPlace(&cam->inv_rot_mtx, &view_pos);
                if (view_pos.z > 0.0f) {
                    if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
                        RenderFrameContext *frame = Camera_GetFrameContext();
                        TwineMatrix4f *scratch_a = Camera_GetScratchMatrixA();
                        N64Mtx *n64_mtx;
                        GbiCmd *dl;
                        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;

                        gAngle_Diff12Bit_State_2 = mtx_slot;
                        n64_mtx = &frame->mtx_pool[mtx_slot];
                        gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
                        Matrix_SetScaleTranslateF(&scratch_a->m[0][0], view_pos.x * 64.0f, view_pos.y * 64.0f, view_pos.z * 64.0f, glow_scale);
                        guMtxF2L(scratch_a->m, n64_mtx);

                        dl = Camera_AllocMainDlCmd(2U);
                        dl[0].hi = 0xDA380003U;
                        dl[0].lo = Camera_K0ToPhys(n64_mtx);
                        dl[1].hi = 0xFA000000U;
                        dl[1].lo = ((u32)env_r << 24) | ((u32)env_g << 16) | ((u32)env_b << 8) | 0xFFU;
                        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(prop->mesh_entry));

                        if (((u32)prop->flags >> 2) & 2U) {
                            s32 flare_entries[5];
                            Vec3f hit_normal;

                            flare_entries[0] = ModelAsset_GetEntry(1, 0x18A);
                            flare_entries[1] = ModelAsset_GetEntry(2, 0x18A);
                            flare_entries[2] = ModelAsset_GetEntry(3, 0x18A);
                            flare_entries[3] = ModelAsset_GetEntry(4, 0x18A);
                            flare_entries[4] = ModelAsset_GetEntry(5, 0x18A);

                            if ((u8)Light_CollectAffectingLights(&cam->base_pos, &prop->pos, cam->current_room, &hit_normal, 0, 0, 0, 1, 0) != 0U) {
                                f32 radial_dist = Vec2_LengthApprox(view_pos.x, view_pos.y);

                                if (radial_dist < 127.0f) {
                                    f32 proj_scale = 25.0f / view_pos.z;
                                    Vec3f screen_center;
                                    Vec3f ray_dir;
                                    Vec3f flare_pos;
                                    s32 flare_idx;

                                    screen_center.x = 0.0f;
                                    screen_center.y = 0.0f;
                                    screen_center.z = 25.0f;
                                    view_pos.x *= proj_scale;
                                    view_pos.y *= proj_scale;
                                    view_pos.z *= proj_scale;
                                    Vec3_Sub(&screen_center, &view_pos, &ray_dir);

                                    for (flare_idx = 0; flare_idx < 10; flare_idx++) {
                                        Vec3_Scale(&ray_dir, flare_offsets[flare_idx], &flare_pos);
                                        Vec3_Add(&view_pos, &flare_pos, &flare_pos);

                                        if (flare_idx == 0) {
                                            f32 glare;

                                            radial_dist = Vec2_LengthApprox(flare_pos.x, flare_pos.y);
                                            glare = (16.0f - radial_dist) * 0.03125f;
                                            if (cam->flags & 2) {
                                                f32 dist_scale = Vec3_DistanceApprox(&cam->base_pos, &prop->pos) * 0.125f;
                                                if (dist_scale > 1.0f) {
                                                    glare /= dist_scale;
                                                }
                                            }
                                            if (cam->glare_alpha < glare) {
                                                cam->glare_alpha = glare;
                                            }
                                            if (cam->glare_alpha > 1.0f) {
                                                cam->glare_alpha = 1.0f;
                                            }
                                            if (cam->glare_alpha < 0.0f) {
                                                cam->glare_alpha = 0.0f;
                                            }
                                            if (cam->flags & 2) {
                                                break;
                                            }
                                        }

                                        if (radial_dist < 127.0f) {
                                            f32 flare_scale = flare_scales[flare_idx];

                                            if (gAngle_Diff12Bit_State_2 >= (u32)gAngle_Diff12Bit_State_1) {
                                                break;
                                            }
                                            {
                                                TwineMatrix4f *scratch_b = Camera_GetScratchMatrixB();
                                                MeshDisplayEntry *flare_mesh = Camera_S32AsMeshDisplayEntry(flare_entries[flare_sprite_idx[flare_idx]]);
                                                u32 f_slot = gAngle_Diff12Bit_State_2 + 1U;
                                                N64Mtx *f_mtx = &frame->mtx_pool[f_slot];
                                                GbiCmd *sky_dl;

                                                gAngle_Diff12Bit_State_2 = f_slot;
                                                gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(f_mtx);
                                                guTranslateF(scratch_a->m, flare_pos.x * 64.0f, flare_pos.y * 64.0f, flare_pos.z * 64.0f);
                                                guScaleF(scratch_b->m, flare_scale, flare_scale, flare_scale);
                                                guMtxCatF(scratch_b->m, scratch_a->m, scratch_a->m);
                                                guMtxF2L(scratch_a->m, f_mtx);

                                                sky_dl = Camera_AllocSkyDlCmd(2U);
                                                sky_dl[0].hi = 0xDA380003U;
                                                sky_dl[0].lo = Camera_K0ToPhys(f_mtx);
                                                sky_dl[1].hi = 0xFA000000U;
                                                sky_dl[1].lo = ((u32)flare_r[flare_idx] << 24) | ((u32)flare_g[flare_idx] << 16) | ((u32)flare_b[flare_idx] << 8);

                                                if ((flare_mesh->dl_cmds != 0) || (ModelAsset_BuildDisplayList(flare_mesh), flare_mesh->dl_cmds != 0)) {
                                                    if (!(flare_mesh->frame_stamp & 0x80U)) {
                                                        flare_mesh->frame_stamp = gModelRender_SubmitDlAtS32_Buffer[0];
                                                    }
                                                    sky_dl = Camera_AllocSkyDlCmd(1U);
                                                    sky_dl->hi = 0xDE000000U;
                                                    sky_dl->lo = (u32)flare_mesh->dl_cmds;
                                                }
                                            }
                                        }
                                    }
                                    if (flare_idx >= 10) {
                                        GbiCmd *sky_dl = Camera_AllocSkyDlCmd(1U);
                                        sky_dl->hi = 0xFA000000U;
                                        sky_dl->lo = 0xFFFFFFFFU;
                                    }
                                }
                            }
                        }
                    } else {
                        break;
                    }
                }
            }
            prop = prop->next;
        }
        room = room->next;
    }

    Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
}

void Render_DrawForegroundOverlayActor(void *camera) {
    CameraContext *cam = camera;

    if (!(cam->flags & 4) && (gCamera_ForegroundPrimaryMesh != 0)) {
        MeshDisplayEntry *primary_mesh = Camera_GetForegroundPrimaryMesh();

        if (!(cam->flags & 0x20)) {
            MeshDisplayEntry *secondary_mesh;

            Render_EmitActorEnvColor(cam->current_room, cam);
            Viewport_EmitCameraScissor(cam);
            if (gRender_DrawFrameScene_Flag_2 != 2) {
                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                gRender_DrawFrameScene_Flag_2 = 2;
                dl->hi = 0xDE000000U;
                dl->lo = (u32)(uintptr_t)(&gRender_DrawForegroundOverlayActor_Block);
            }
            if (gRender_DrawFrameScene_State_2 != 1) {
                GbiCmd *dl = Camera_AllocMainDlCmd(1U);
                gRender_DrawFrameScene_State_2 = 1;
                dl->hi = 0xFC40FE03U;
                dl->lo = (cam->flags & 3) ? 0xFFFFF378U : 0xFF0FF37FU;
            }
            if (gRender_DrawFrameScene_Flag_3 != 3) {
                gRender_DrawFrameScene_Flag_3 = 3;
                Camera_PushClippedModelMatrix(cam, gMission_ResetTimerDigits_Value_2);
            }
            Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(primary_mesh));

            secondary_mesh = Camera_GetForegroundSecondaryMesh();
            if (secondary_mesh != NULL) {
                if (secondary_mesh->render_mode != 1U) {
                    ModelRender_SubmitGbiState(cam, secondary_mesh->render_mode, 0);
                }
                gRender_DrawFrameScene_Flag_3 = 3;
                Camera_PushClippedModelMatrix(cam, gMission_ResetTimerDigits_Value_1);
                Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(secondary_mesh));
            }
        }
    }
}

void Render_DrawAlphaSortedPass(void *camera, void *unused_ctx) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();
    GbiCmd *dl;

    (void)unused_ctx;

    if (gRender_DrawFrameScene_State_2 != 1) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 1;
        dl->hi = 0xFC40FE03U;
        dl->lo = (cam->flags & 3) ? 0xFFFFF378U : 0xFF0FF37FU;
    }
    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }
    if (gRender_DrawFrameScene_Flag_2 != 0) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 0;
        dl->hi = 0xDE000000U;
        dl->lo = (cam->flags & 3) ? (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_1) : (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_5);
    }

    dl = Camera_AllocMainDlCmd(1U);
    dl->hi = 0xDA380003U;
    dl->lo = Camera_K0ToPhys(Camera_GetFrameContext()->mtx_pool);

    while (room != NULL) {
        Light_ComputeRoomProjBounds(room, cam);
        Render_EmitActorEnvColor(room, cam);
        Viewport_EmitEntityScissor(room, cam);
        if (room->mesh_entry != NULL) {
            Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(room->mesh_entry));
        }
        room = room->next;
    }

    if (gRender_DrawFrameScene_Flag_2 != 3) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 3;
        dl->hi = 0xDE000000U;
        dl->lo = (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_3);
    }

    room = Camera_GetVisibleRoomHead();
    while (room != NULL) {
        if (((u32)room->flags >> 2) & 0x200U) {
            f32 refl_y2 = 2.0f * room->mesh_entry->reflection_plane_y;

            if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
                RenderFrameContext *frame = Camera_GetFrameContext();
                TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
                u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
                N64Mtx *n64_mtx;

                Render_EmitActorEnvColor(room, cam);
                Viewport_EmitEntityScissor(room, cam);
                gAngle_Diff12Bit_State_2 = mtx_slot;
                n64_mtx = &frame->mtx_pool[mtx_slot];
                gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
                guMtxIdentF(scratch->m);
                guScaleF(scratch->m, 1.0f, -1.0f, 1.0f);
                scratch->m[3][1] = refl_y2 * 64.0f;
                guMtxF2L(scratch->m, n64_mtx);

                dl = Camera_AllocMainDlCmd(1U);
                dl->hi = 0xDA380003U;
                dl->lo = Camera_K0ToPhys(n64_mtx);
                Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(room->mesh_entry));
            } else {
                break;
            }
        }
        room = room->next;
    }
}

void Render_DrawShadowAndDecalPass(void *camera) {
    CameraContext *cam = camera;
    WorldEntity *entity = Camera_GetShadowEntityHead();

    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }
    Viewport_EmitCameraScissor(cam);

    while (entity != NULL) {
        RoomNode *entity_room = entity->room;
        RoomNode *cam_room = cam->current_room;
        RoomNode *env_room;

        if (entity_room == cam_room) {
            env_room = entity_room;
        } else {
            RoomPortalLink *portal = entity_room->visual_hdr->portal_links;
            s32 linked_to_cam_room = 0;

            while (portal != NULL) {
                if (portal->target_room == cam_room) {
                    linked_to_cam_room = 1;
                    break;
                }
                portal = portal->next;
            }
            if (linked_to_cam_room != 0) {
                env_room = cam_room;
            } else {
                Render_UpdateActorTintAndLight(entity_room);
                env_room = entity_room;
            }
        }

        Render_EmitActorEnvColor(env_room, cam);
        if ((u8)Light_TestSphereInPlanes(&entity->pos, entity->radius * entity->scale, cam->current_room, cam) != 0U) {
            AttachmentNode *attach;

            entity->flags |= 4;
            ModelRender_DrawHeldProp(entity_room, entity, cam, Camera_S32AsMeshDisplayEntry(gRender_QueueOrDrawEntity_State), 0);
            if (((u32)entity_room->flags >> 2) & 0x200U) {
                ModelRender_DrawHeldProp(entity_room, entity, cam, Camera_S32AsMeshDisplayEntry(gRender_QueueOrDrawEntity_State), 1);
            }

            attach = entity->attachments;
            if (attach != NULL) {
                while (attach != NULL) {
                    if (attach->is_hud_space == 0) {
                        if (gRender_DrawFrameScene_Flag_3 != 0) {
                            gRender_DrawFrameScene_Flag_3 = 0;
                            Camera_BindWorldProjection();
                        }
                    } else if (gRender_DrawFrameScene_Flag_3 != 4) {
                        gRender_DrawFrameScene_Flag_3 = 4;
                        Camera_BindHudProjection();
                    }
                    ModelRender_SubmitGbiState(cam, attach->mesh_entry->render_mode, 0);
                    Render_PushAttachmentModelMatrix(attach, entity);
                    attach = attach->next;
                }
                if (gRender_DrawFrameScene_Flag_3 != 0) {
                    gRender_DrawFrameScene_Flag_3 = 0;
                    Camera_BindWorldProjection();
                }
            }
        }

        entity->flags &= ~0x800;
        entity = entity->next_shadow;
    }
}

static void Render_QueueOrDrawEntity(WorldEntity *entity, RoomNode *room, CameraContext *cam, s32 draw_reflection) {
    if (entity->flags & 0x00101000) {
        u32 slot = gRender_QueueOrDrawEntity_Buffer[0];
        if (slot < 0x10U) {
            WorldEntity **slots = Camera_GetDeferredEntitySlots();
            slots[slot] = entity;
            gRender_QueueOrDrawEntity_Buffer[0] = (u8)(slot + 1U);
        }
    } else {
        f32 bound_radius;

        if ((entity->visual != NULL) && (entity->visual->flags & 0x10U)) {
            bound_radius = entity->radius;
        } else {
            bound_radius = entity->radius * entity->scale;
        }
        if ((entity->flags & 0x8000) || ((u8)Light_TestSphereInPlanes(&entity->pos, bound_radius, room, cam) != 0U)) {
            entity->flags |= 4;
            ModelRender_DrawActor(entity, cam, Camera_S32AsMeshDisplayEntry(gRender_QueueOrDrawEntity_State), 0);
            if ((draw_reflection != 0) && (((u32)room->flags >> 2) & 0x200U)) {
                ModelRender_DrawActor(entity, cam, Camera_S32AsMeshDisplayEntry(gRender_QueueOrDrawEntity_State), 1);
            }
        }
    }
}

void Render_DrawParticlePass(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();

    Viewport_EmitCameraScissor(cam);
    while (room != NULL) {
        WorldEntity *entity = room->entity_list;

        if (entity != NULL) {
            Render_EmitActorEnvColor(room, cam);
            while (entity != NULL) {
                switch ((RenderActorKind)entity->actor_type) {
                case RENDER_ACTOR_NONE:
                    break;
                case RENDER_ACTOR_EFFECT_DEFAULT:
                default:
                    if (!(entity->flags & 0x20000)) {
                        Render_QueueOrDrawEntity(entity, room, cam, 1);
                    }
                    break;
                }
                entity = entity->next;
            }
        }
        room = room->next;
    }
}

void Render_DrawWaterAndEffectPass(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();

    Viewport_EmitCameraScissor(cam);
    while (room != NULL) {
        WorldEntity *entity = room->entity_list;

        Render_EmitActorEnvColor(room, cam);
        while (entity != NULL) {
            switch ((RenderActorKind)entity->actor_type) {
            case RENDER_ACTOR_KIND_3:
            case RENDER_ACTOR_KIND_4:
            case RENDER_ACTOR_KIND_5:
            case RENDER_ACTOR_KIND_6:
            case RENDER_ACTOR_KIND_7:
            case RENDER_ACTOR_KIND_8:
            case RENDER_ACTOR_KIND_9:
            case RENDER_ACTOR_KIND_10:
            case RENDER_ACTOR_KIND_12:
            case RENDER_ACTOR_KIND_13:
            case RENDER_ACTOR_KIND_15:
            case RENDER_ACTOR_KIND_16:
                Render_QueueOrDrawEntity(entity, room, cam, 0);
                break;
            case RENDER_ACTOR_KIND_11:
            case RENDER_ACTOR_EFFECT_DEFAULT:
            default:
                break;
            }
            entity = entity->next;
        }
        room = room->next;
    }
}

void Render_ClearEffectPassFlags(void *camera) {
    CameraContext *cam = camera;
    WorldEntity **slots = Camera_GetDeferredEntitySlots();
    u32 count = gRender_QueueOrDrawEntity_Buffer[0];
    u32 i;

    for (i = 0U; i < count; i++) {
        WorldEntity *entity = slots[i];
        entity->flags |= 4;
        ModelRender_DrawActor(entity, cam, Camera_S32AsMeshDisplayEntry(gRender_QueueOrDrawEntity_State), 0);
    }
}

static void Render_EmitVisorCombineIfNeeded(CameraContext *cam) {
    if (gRender_DrawFrameScene_State_2 != 4) {
        gRender_DrawFrameScene_State_2 = 4;
        switch ((CameraVisorMode)(cam->flags & 7)) {
        case CAM_VISOR_THERMAL: {
            GbiCmd *dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xFC121824U;
            dl->lo = 0xFF33FFFFU;
            break;
        }
        case CAM_VISOR_NIGHT:
        case CAM_VISOR_SCOPE: {
            GbiCmd *dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xFC119823U;
            dl->lo = 0xFF32FF7FU;
            break;
        }
        default:
            break;
        }
    }
}

void Render_DrawTranslucentWorldPass(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();
    GbiCmd *dl;

    Camera_SetDeferredPropHead(NULL);
    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }
    if (gRender_DrawFrameScene_Flag_2 != 0) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 0;
        dl->hi = 0xDE000000U;
        dl->lo = (cam->flags & 3) ? (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_1) : (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_5);
    }
    if (gRender_DrawFrameScene_State_2 != 1) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 1;
        dl->hi = 0xFC40FE03U;
        dl->lo = (cam->flags & 3) ? 0xFFFFF378U : 0xFF0FF37FU;
    }

    while (room != NULL) {
        RoomStaticProp *prop = room->static_props;

        Viewport_EmitEntityScissor(room, cam);
        Render_EmitActorEnvColor(room, cam);

        while (prop != NULL) {
            MeshDisplayEntry *mesh = prop->mesh_entry;

            if ((mesh != NULL) && (mesh->render_mode != 0xBU) && !(((u32)prop->flags >> 2) & 1U) &&
                ((u8)Light_TestSphereInPlanes(&prop->cull_center, prop->cull_radius, room, cam) != 0U)) {
                u32 mode_bits = (u32)prop->flags >> 2;

                if (mode_bits & 0xCU) {
                    if (mode_bits & 4U) {
                        if ((mesh->dl_cmds != 0) || (ModelAsset_BuildDisplayList(mesh), mesh->dl_cmds != 0)) {
                            if (!(mesh->frame_stamp & 0x80U)) {
                                mesh->frame_stamp = gModelRender_SubmitDlAtS32_Buffer[0];
                            }
                            Render_MarkVisibleRoomActors(prop);
                        }
                        if (!(cam->flags & 4)) {
                            prop->deferred_next = Camera_GetDeferredPropHead();
                            Camera_SetDeferredPropHead(prop);
                        }
                    } else {
                        prop->deferred_next = Camera_GetDeferredPropHead();
                        Camera_SetDeferredPropHead(prop);
                    }
                } else {
                    u32 xform_mode = ((u32)prop->transform_flags >> 23) & 3U;
                    u32 mtx_lo;

                    if (xform_mode != 0U) {
                        RenderFrameContext *frame = Camera_GetFrameContext();
                        TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
                        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
                        N64Mtx *n64_mtx;

                        if (gAngle_Diff12Bit_State_2 >= (u32)gAngle_Diff12Bit_State_1) {
                            break;
                        }
                        gAngle_Diff12Bit_State_2 = mtx_slot;
                        n64_mtx = &frame->mtx_pool[mtx_slot];
                        gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
                        if (xform_mode & 2U) {
                            Camera_BuildEulerTransformMatrix(scratch->m, prop->rot.x, prop->rot.y, prop->rot.z, prop->pos.x * 64.0f, prop->pos.y * 64.0f, prop->pos.z * 64.0f);
                        } else {
                            guTranslateF(scratch->m, prop->pos.x * 64.0f, prop->pos.y * 64.0f, prop->pos.z * 64.0f);
                        }
                        guMtxF2L(scratch->m, n64_mtx);
                        mtx_lo = Camera_K0ToPhys(n64_mtx);
                    } else {
                        mtx_lo = Camera_K0ToPhys(Camera_GetFrameContext()->mtx_pool);
                    }

                    dl = Camera_AllocMainDlCmd(1U);
                    dl->hi = 0xDA380003U;
                    dl->lo = mtx_lo;

                    if (((u32)prop->flags >> 2) & 0x400U) {
                        if (gRender_DrawFrameScene_Flag_2 != 5) {
                            gRender_DrawFrameScene_Flag_2 = 5;
                            switch ((CameraVisorMode)(cam->flags & 7)) {
                            case CAM_VISOR_NIGHT:
                                dl = Camera_AllocMainDlCmd(1U);
                                dl->hi = 0xDE000000U;
                                dl->lo = (u32)(uintptr_t)(&gCombat_ProcessActorHitReaction_Block);
                                break;
                            case CAM_VISOR_THERMAL:
                            case CAM_VISOR_SCOPE:
                                dl = Camera_AllocMainDlCmd(1U);
                                dl->hi = 0xDE000000U;
                                dl->lo = (u32)(uintptr_t)(&gRender_DrawTranslucentWorldPass_Block);
                                break;
                            default:
                                break;
                            }
                        }
                        Render_EmitVisorCombineIfNeeded(cam);
                        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(prop->mesh_entry));
                        if (gRender_DrawFrameScene_Flag_2 != 0) {
                            dl = Camera_AllocMainDlCmd(1U);
                            gRender_DrawFrameScene_Flag_2 = 0;
                            dl->hi = 0xDE000000U;
                            dl->lo = (cam->flags & 3) ? (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_1) : (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_5);
                        }
                        if (gRender_DrawFrameScene_State_2 != 1) {
                            dl = Camera_AllocMainDlCmd(1U);
                            gRender_DrawFrameScene_State_2 = 1;
                            dl->hi = 0xFC40FE03U;
                            dl->lo = (cam->flags & 3) ? 0xFFFFF378U : 0xFF0FF37FU;
                        }
                    } else {
                        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(prop->mesh_entry));
                    }
                }
            }
            prop = prop->next;
        }
        room = room->next;
    }
}

void Render_DrawDeferredHighlightPass(void *camera) {
    CameraContext *cam = camera;
    RoomStaticProp *prop = Camera_GetDeferredPropHead();
    RoomNode *prev_room = NULL;

    if (prop != NULL) {
        Viewport_EmitCameraScissor(cam);
        if (gRender_DrawFrameScene_Flag_3 != 0) {
            gRender_DrawFrameScene_Flag_3 = 0;
            Camera_BindWorldProjection();
        }
        if (gRender_DrawFrameScene_Flag_2 != 8) {
            GbiCmd *dl = Camera_AllocMainDlCmd(1U);
            gRender_DrawFrameScene_Flag_2 = 8;
            dl->hi = 0xDE000000U;
            dl->lo = (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_4);
        }
        Render_EmitVisorCombineIfNeeded(cam);

        while (prop != NULL) {
            RoomNode *owner_room = prop->owner_room;
            u32 xform_mode = ((u32)prop->transform_flags >> 23) & 3U;
            u32 mtx_lo;
            GbiCmd *dl;

            if (owner_room != prev_room) {
                Render_EmitActorEnvColor(owner_room, cam);
                Viewport_EmitEntityScissor(owner_room, cam);
                prev_room = owner_room;
            }

            if (xform_mode != 0U) {
                RenderFrameContext *frame = Camera_GetFrameContext();
                TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
                u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
                N64Mtx *n64_mtx;

                if (gAngle_Diff12Bit_State_2 >= (u32)gAngle_Diff12Bit_State_1) {
                    break;
                }
                gAngle_Diff12Bit_State_2 = mtx_slot;
                n64_mtx = &frame->mtx_pool[mtx_slot];
                gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
                if (xform_mode & 2U) {
                    Camera_BuildEulerTransformMatrix(scratch->m, prop->rot.x, prop->rot.y, prop->rot.z, prop->pos.x * 64.0f, prop->pos.y * 64.0f, prop->pos.z * 64.0f);
                } else {
                    guTranslateF(scratch->m, prop->pos.x * 64.0f, prop->pos.y * 64.0f, prop->pos.z * 64.0f);
                }
                guMtxF2L(scratch->m, n64_mtx);
                mtx_lo = Camera_K0ToPhys(n64_mtx);
            } else {
                mtx_lo = Camera_K0ToPhys(Camera_GetFrameContext()->mtx_pool);
            }

            dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xDA380003U;
            dl->lo = mtx_lo;
            Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(prop->mesh_entry));
            prop = prop->deferred_next;
        }
    }
}

void Render_DrawAdditiveEffectPass(void *camera, void *unused_ctx) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();
    GbiCmd *dl;

    (void)unused_ctx;

    if (gRender_DrawFrameScene_Flag_2 != 3) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 3;
        dl->hi = 0xDE000000U;
        dl->lo = (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_3);
    }
    if (gRender_DrawFrameScene_State_2 != 1) {
        dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 1;
        dl->hi = 0xFC40FE03U;
        dl->lo = (cam->flags & 3) ? 0xFFFFF378U : 0xFF0FF37FU;
    }
    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }

    while (room != NULL) {
        if (((u32)room->flags >> 2) & 0x200U) {
            RoomStaticProp *prop = room->static_props;

            Render_EmitActorEnvColor(room, cam);
            Viewport_EmitEntityScissor(room, cam);
            while (prop != NULL) {
                MeshDisplayEntry *mesh = prop->mesh_entry;

                if ((mesh != NULL) && (mesh->render_mode != 0xBU) && !(((u32)prop->flags >> 2) & 0xDU)) {
                    f32 plane_y = room->mesh_entry->reflection_plane_y;

                    if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
                        RenderFrameContext *frame = Camera_GetFrameContext();
                        TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
                        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
                        N64Mtx *n64_mtx;
                        f32 mirrored_y = plane_y - (prop->pos.y - plane_y);

                        gAngle_Diff12Bit_State_2 = mtx_slot;
                        n64_mtx = &frame->mtx_pool[mtx_slot];
                        gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
                        Camera_BuildEulerTransformMatrix(scratch->m, prop->rot.x, prop->rot.y, prop->rot.z, prop->pos.x * 64.0f, mirrored_y * 64.0f, prop->pos.z * 64.0f);
                        scratch->m[0][1] = -scratch->m[0][1];
                        scratch->m[1][1] = -scratch->m[1][1];
                        scratch->m[2][1] = -scratch->m[2][1];
                        guMtxF2L(scratch->m, n64_mtx);

                        dl = Camera_AllocMainDlCmd(1U);
                        dl->hi = 0xDA380003U;
                        dl->lo = Camera_K0ToPhys(n64_mtx);
                        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(prop->mesh_entry));
                    } else {
                        break;
                    }
                }
                prop = prop->next;
            }
        }
        room = room->next;
    }
}

void Render_PushActorModelMatrix(void *actor) {
    AttachmentNode *attach = actor;
    MeshDisplayEntry *mesh = attach->mesh_entry;

    if ((mesh != NULL) && (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1)) {
        RenderFrameContext *frame = Camera_GetFrameContext();
        TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
        N64Mtx *n64_mtx;
        GbiCmd *dl;

        gAngle_Diff12Bit_State_2 = mtx_slot;
        n64_mtx = &frame->mtx_pool[mtx_slot];
        gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
        Camera_BuildEulerTransformMatrix(scratch->m, attach->rot.x * 0.0015339808f, attach->rot.y * 0.0015339808f, attach->rot.z * 0.0015339808f, attach->pos.x * 64.0f, attach->pos.y * 64.0f, attach->pos.z * 64.0f);
        guMtxF2L(scratch->m, n64_mtx);

        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDA380003U;
        dl->lo = Camera_K0ToPhys(n64_mtx);
        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(mesh));
    }
}

void Render_PushAttachmentModelMatrix(void *actor, void *offset_vec) {
    AttachmentNode *attach = actor;
    WorldEntity *parent = offset_vec;
    MeshDisplayEntry *mesh = attach->mesh_entry;

    if ((mesh != NULL) && (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1)) {
        RenderFrameContext *frame = Camera_GetFrameContext();
        TwineMatrix4f *scratch_a = Camera_GetScratchMatrixA();
        TwineMatrix4f *scratch_b = Camera_GetScratchMatrixB();
        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
        N64Mtx *n64_mtx;
        GbiCmd *dl;

        gAngle_Diff12Bit_State_2 = mtx_slot;
        n64_mtx = &frame->mtx_pool[mtx_slot];
        gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(n64_mtx);
        Camera_BuildEulerTransformMatrix(scratch_a->m, attach->rot.x * 0.0015339808f, attach->rot.y * 0.0015339808f, attach->rot.z * 0.0015339808f, attach->pos.x * 64.0f, attach->pos.y * 64.0f, attach->pos.z * 64.0f);
        Camera_BuildEulerTransformMatrix(scratch_b->m, parent->rot.x * 0.0015339808f, parent->rot.y * 0.0015339808f, parent->rot.z * 0.0015339808f, parent->pos.x * 64.0f, parent->pos.y * 64.0f, parent->pos.z * 64.0f);
        guMtxCatF(scratch_a->m, scratch_b->m, scratch_a->m);
        guMtxF2L(scratch_a->m, n64_mtx);

        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDA380003U;
        dl->lo = Camera_K0ToPhys(n64_mtx);
        Render_SubmitDisplayListSegment(Camera_MeshAsS32Ptr(mesh));
    }
}

void Render_DrawOutlinePass(void *camera) {
    CameraContext *cam = camera;
    RoomNode *room = Camera_GetVisibleRoomHead();

    if (gRender_DrawFrameScene_Flag_3 != 4) {
        gRender_DrawFrameScene_Flag_3 = 4;
        Camera_BindHudProjection();
    }

    while (room != NULL) {
        AttachmentNode *room_attach = room->attachments;
        WorldEntity *entity = room->entity_list;
        s32 need_room_setup = 1;

        while (room_attach != NULL) {
            if (need_room_setup != 0) {
                Viewport_EmitEntityScissor(room, cam);
                Render_EmitActorEnvColor(room, cam);
                need_room_setup = 0;
            }
            ModelRender_SubmitGbiState(cam, room_attach->mesh_entry->render_mode, 0);
            Render_PushActorModelMatrix(room_attach);
            room_attach = room_attach->next;
        }

        while (entity != NULL) {
            if (!(entity->flags & 0x20000)) {
                AttachmentNode *ent_attach = entity->attachments;

                while (ent_attach != NULL) {
                    if (need_room_setup != 0) {
                        Viewport_EmitEntityScissor(room, cam);
                        Render_EmitActorEnvColor(room, cam);
                        need_room_setup = 0;
                    }
                    ModelRender_SubmitGbiState(cam, ent_attach->mesh_entry->render_mode, 0);
                    Render_PushAttachmentModelMatrix(ent_attach, entity);
                    ent_attach = ent_attach->next;
                }
            }
            entity = entity->next;
        }
        room = room->next;
    }
}

void Render_EndSceneRender(void) {
    GbiCmd *end_dl;
    GbiCmd *main_dl;

    Viewport_EmitCameraScissor(NULL);
    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }

    end_dl = Camera_AllocSceneEndDlCmd(1U);
    end_dl->hi = 0xDF000000U;
    end_dl->lo = 0U;

    main_dl = Camera_AllocMainDlCmd(1U);
    main_dl->hi = 0xDE000000U;
    main_dl->lo = Camera_GetFrameContext()->scene_end_dl;

    gRender_DrawFrameScene_State_2 = -1;
    gRender_DrawFrameScene_Flag_2 = -1;
    gRender_DrawFrameScene_Flag_3 = -1;
    gRender_SetCycleType_State = -1;
}

void Render_SetupSkyPass(void *camera) {
    CameraContext *cam = camera;
    GbiCmd *sky_dl;
    GbiCmd *main_dl;

    Viewport_EmitCameraScissor(cam);
    if (gRender_DrawFrameScene_Flag_3 != 2) {
        gRender_DrawFrameScene_Flag_3 = 2;
        Camera_BindSkyProjection();
    }
    if (gRender_DrawFrameScene_Flag_2 != 6) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 6;
        dl->hi = 0xDE000000U;
        dl->lo = (u32)(uintptr_t)(&gRender_SetupSkyPass_Block);
    }
    if (gRender_DrawFrameScene_State_2 != 2) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 2;
        dl->hi = 0xFC419883U;
        dl->lo = 0xFF32FF7FU;
    }

    Render_SetCycleType(cam, 2);

    sky_dl = Camera_AllocSkyDlCmd(1U);
    sky_dl->hi = 0xDF000000U;
    sky_dl->lo = 0U;

    main_dl = Camera_AllocMainDlCmd(1U);
    main_dl->hi = 0xDE000000U;
    main_dl->lo = Camera_GetFrameContext()->sky_dl;

    Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
}

void Render_SetupOverlayPass(void *camera) {
    CameraContext *cam = camera;
    GbiCmd *pre_dl;
    GbiCmd *post_dl;
    GbiCmd *main_dl;
    u32 env_r;
    u32 env_b;

    Viewport_EmitCameraScissor(cam);
    if (gRender_DrawFrameScene_Flag_3 != 1) {
        gRender_DrawFrameScene_Flag_3 = 1;
        Camera_BindOrthoProjection();
    }
    if (gRender_DrawFrameScene_Flag_2 != 8) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_Flag_2 = 8;
        dl->hi = 0xDE000000U;
        dl->lo = (u32)(uintptr_t)(&gModelRender_SubmitGbiState_Block_4);
    }
    if (gRender_DrawFrameScene_State_2 != 2) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        gRender_DrawFrameScene_State_2 = 2;
        dl->hi = 0xFC419883U;
        dl->lo = 0xFF32FF7FU;
    }

    Render_SetCycleType(cam, 2);
    pre_dl = Camera_AllocOverlayPreDlCmd(1U);
    pre_dl->hi = 0xDF000000U;
    pre_dl->lo = 0U;

    env_b = 0U;
    if (cam->flags & 2) {
        env_r = 0U;
    } else {
        env_b = 0xFFU;
        if (cam->flags & 4) {
            return;
        }
        {
            GbiCmd *blend_dl = Camera_AllocMainDlCmd(1U);
            blend_dl->hi = 0xFB000000U;
            blend_dl->lo = 0xFFU;
            env_r = 0xFFU;
        }
    }

    main_dl = Camera_AllocMainDlCmd(3U);
    main_dl[0].hi = 0xFA000000U;
    main_dl[0].lo = (env_r << 24) | (0xFFU << 16) | (env_b << 8) | 0xFFU;
    main_dl[1].hi = 0xFB000000U;
    main_dl[1].lo = 0xFFU;
    main_dl[2].hi = 0xDE000000U;
    main_dl[2].lo = Camera_GetFrameContext()->overlay_pre_dl;

    if (gRender_DrawFrameScene_Flag_3 != 0) {
        gRender_DrawFrameScene_Flag_3 = 0;
        Camera_BindWorldProjection();
    }

    post_dl = Camera_AllocOverlayPostDlCmd(1U);
    post_dl->hi = 0xDF000000U;
    post_dl->lo = 0U;

    main_dl = Camera_AllocMainDlCmd(1U);
    main_dl->hi = 0xDE000000U;
    main_dl->lo = Camera_GetFrameContext()->overlay_post_dl;

    Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
}

void Render_MarkVisibleRoomActors(void *room) {
    RoomStaticProp *prop = room;
    MeshDisplayEntry *mesh = prop->mesh_entry;

    if (mesh != NULL) {
        const GbiCmd *dl = Camera_S32AsGbiCmd(mesh->dl_cmds);
        s32 done = 0;

        while (done == 0) {
            u32 opcode = dl->hi & 0xFF000000U;

            if (opcode == 0xDF000000U) {
                done = 1;
            } else if (opcode == 0x01000000U) {
                u32 count = (dl->hi >> 12) & 0xFFU;
                GbiVertex *vtx = Camera_PhysToK0Vertices(dl->lo);

                if (count == 0U) {
                    done = 1;
                } else {
                    const s8 *ripple = Camera_GetRippleWaveTable();
                    u32 i;

                    for (i = 0U; i < count; i++, vtx++) {
                        s32 phase = ((s32)gRender_MarkVisibleRoomActors_State + (s32)vtx->x + (s32)vtx->z) & 0x7F;
                        vtx->y = (s16)(ripple[phase] * 4);
                    }
                }
            }
            dl++;
        }
    }
}
