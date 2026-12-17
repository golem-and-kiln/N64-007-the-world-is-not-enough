/* Modular unit camera/camera_control: Camera_DestroyPlayerCameraActor, Camera_UpdatePlayerCameraActor, Camera_SpawnPropActor and helpers. */

#include "game_api.h"
#include "camera/camera_and_gbi.h"

static void Camera_StepOscillationTimer(CameraActor *cam_actor, CameraTimerState *timer);
static void Render_SetupViewportEntry(N64Viewport *vp, const CameraContext *cam, f32 scale_factor, s16 vscale_z, s16 vtrans_z, s32 apply_visor_wobble);

void Camera_DestroyPlayerCameraActor(void *actor) {
    CameraActor *cam_actor = actor;

    if (cam_actor != NULL) {
        cam_actor->flags |= 1;
        Memory_FreeTagged(Camera_GetPlayerState(), 0xE);
        Camera_SetPlayerState(NULL);
    }
}

static void Camera_StepOscillationTimer(CameraActor *cam_actor, CameraTimerState *timer) {
    u8 remaining = (u8)(timer->countdown - 1U);
    timer->countdown = remaining;
    if (remaining == 0U) {
        s16 next_state = (s16)(((u16)cam_actor->state_mode + 1U) & 3U);
        cam_actor->state_mode = next_state;
        if ((next_state == CAM_OSC_HOLD_TOP) || (next_state == CAM_OSC_HOLD_BOTTOM)) {
            timer->countdown = 5U;
        } else {
            timer->countdown = 0x78U;
        }
    }
}

void Camera_UpdatePlayerCameraActor(void *actor) {
    CameraActor *cam_actor = actor;
    CameraTimerState *timer = cam_actor->timer_state;
    CameraPlayerState *player_cam = Camera_GetPlayerState();

    switch (cam_actor->state_mode) {
    case CAM_OSC_ROTATE_UP:
        cam_actor->angle_units += 3.0f;
        player_cam->fov_angle_rad = cam_actor->angle_units * 0.0015339808f;
        Camera_StepOscillationTimer(cam_actor, timer);
        break;
    case CAM_OSC_HOLD_TOP:
        Camera_StepOscillationTimer(cam_actor, timer);
        break;
    case CAM_OSC_ROTATE_DOWN:
        cam_actor->angle_units -= 3.0f;
        player_cam->fov_angle_rad = cam_actor->angle_units * 0.0015339808f;
        Camera_StepOscillationTimer(cam_actor, timer);
        break;
    case CAM_OSC_HOLD_BOTTOM:
        Camera_StepOscillationTimer(cam_actor, timer);
        break;
    default:
        break;
    }
}

void *Camera_SpawnPropActor(s32 spawn_flag, void *room, void *prop_def) {
    CameraActor *spawned = Actor_AllocAndInsertHead(0, spawn_flag, (s32)(uintptr_t)(room));
    CameraPropDef *def = prop_def;

    if (spawned != NULL) {
        spawned->actor_type = 0x4FU;
        ModelAsset_AttachToActor(spawned, (s32)def->model_id, (s32)(*def->bank_id_ptr));
        WorldRoom_AssignActorToRoom(Camera_GetBootWorldRoomList(), spawned, 1U);
    }
    return spawned;
}

void Camera_BuildPerspectiveMatrix(f32 *out_mtx, s16 *out_persp_norm, f32 fovy, f32 aspect, f32 near_plane, f32 far_plane, f32 scale) {
    TwineMatrix4f *mtx = Camera_F32PtrAsMatrix4f(out_mtx);
    f32 half_fov;
    f32 cotangent;
    f32 depth_range;
    f32 inv_scale;
    s32 row;
    s32 col;

    guMtxIdentF(mtx->m);
    half_fov = (f32)((f64)fovy * (kConstFloat_Camera_2E00 / (f64)scale)) * 0.5f;
    cotangent = cosf(half_fov) / sinf(half_fov);
    depth_range = near_plane - far_plane;
    inv_scale = 1.0f / scale;

    mtx->m[3][3] = 0.0f;
    mtx->m[2][3] = -1.0f;
    mtx->m[1][1] = cotangent;
    mtx->m[2][2] = (near_plane + far_plane) / depth_range;
    mtx->m[3][2] = (2.0f * near_plane * far_plane) / depth_range;
    mtx->m[0][0] = cotangent / aspect;

    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            mtx->m[row][col] *= inv_scale;
        }
    }

    if (out_persp_norm != NULL) {
        f64 depth_sum = (f64)(near_plane + far_plane);
        s16 norm_val = -1;

        if (depth_sum > kConstFloat_Camera_2E08) {
            f64 scaled_norm = kConstFloat_Camera_2E10 / depth_sum;
            s32 packed_norm;

            if (scaled_norm >= kConstFloat_Camera_2E18) {
                packed_norm = (s32)(scaled_norm - kConstFloat_Camera_2E18) | (s32)0x80000000U;
            } else {
                packed_norm = (s32)scaled_norm;
            }
            *out_persp_norm = (s16)packed_norm;
            norm_val = 1;
            if ((packed_norm & 0xFFFF) == 0) {
                *out_persp_norm = norm_val;
            }
        } else {
            *out_persp_norm = norm_val;
        }
    }
}

void Camera_PushPerspectiveMatrix(void *out_n64_mtx, s16 *out_persp_norm, f32 fovy, f32 aspect, f32 near_plane, f32 far_plane, f32 scale) {
    TwineMatrix4f persp_mtx;

    Camera_BuildPerspectiveMatrix(&persp_mtx.m[0][0], out_persp_norm, fovy, aspect, near_plane, far_plane, scale);
    guMtxF2L(persp_mtx.m, out_n64_mtx);
}

void Camera_BuildEulerTransformMatrix(void *out_mtx, f32 rot_x, f32 rot_y, f32 rot_z, f32 pos_x, f32 pos_y, f32 pos_z) {
    TwineMatrix4f *mtx = out_mtx;
    f32 sx = sinf(rot_x);
    f32 cx = cosf(rot_x);
    f32 sy = sinf(rot_y);
    f32 cy = cosf(rot_y);
    f32 sz = sinf(rot_z);
    f32 cz = cosf(rot_z);
    f32 sx_sy = sx * sy;
    f32 cx_sy = cx * sy;

    mtx->m[0][3] = 0.0f;
    mtx->m[1][3] = 0.0f;
    mtx->m[2][3] = 0.0f;
    mtx->m[0][2] = -sy;
    mtx->m[3][0] = pos_x;
    mtx->m[3][1] = pos_y;
    mtx->m[3][2] = pos_z;
    mtx->m[3][3] = 1.0f;
    mtx->m[0][0] = cy * cz;
    mtx->m[0][1] = cy * sz;
    mtx->m[1][2] = sx * cy;
    mtx->m[2][2] = cx * cy;
    mtx->m[1][0] = (sx_sy * cz) - (cx * sz);
    mtx->m[2][0] = (cx_sy * cz) + (sx * sz);
    mtx->m[2][1] = (cx_sy * sz) - (cz * sx);
    mtx->m[1][1] = (sx_sy * sz) + (cz * cx);
}

void Camera_UpdateScreenFlash(void *camera) {
    CameraContext *cam = camera;
    GbiCmd *dl;
    u8 fog_r = 0U;
    u8 fog_g = 0U;
    u8 fog_b = 0U;

    if (cam->flags & 1) {
        cam->fog_r = 0U;
        cam->fog_g = 0U;
        cam->fog_b = 0U;
        cam->fog_a = 0xFFU;
        Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
    }
    if (cam->flags & 4) {
        cam->fog_r = gCamera_UpdateScreenFlash_Buffer_19[0];
        cam->fog_g = gCamera_UpdateScreenFlash_Buffer_1[0];
        cam->fog_b = gCamera_UpdateScreenFlash_Buffer_22[0];
        cam->fog_a = 0xFFU;
        Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
    }
    if (cam->flags & 2) {
        cam->fog_r = gCamera_UpdateScreenFlash_Buffer_20[0];
        cam->fog_g = gCamera_UpdateScreenFlash_Buffer_21[0];
        cam->fog_b = gCamera_UpdateScreenFlash_Buffer_23[0];
        cam->fog_a = 0xFFU;
        Render_SetCycleType(cam, 2);
    }

    dl = Camera_AllocMainDlCmd(1U);
    dl->hi = 0xFB000000U;
    dl->lo = ((u32)cam->fog_r << 24) | ((u32)cam->fog_g << 16) | ((u32)cam->fog_b << 8) | (u32)cam->fog_a;

    if (cam->flags & 2) {
        s32 fog_near = (s32)gCamera_UpdateScreenFlash_Buffer_10[0] + 0x7530;
        s32 fog_far = (s32)gCamera_UpdateScreenFlash_Buffer_11[0] - 0x7530;

        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDB080000U;
        dl->lo = (u32)((fog_near << 16) | (fog_far & 0xFFFF));
        fog_r = 0U;
        fog_g = (u8)(((s32)gMission_ResetTimerDigits_Buffer[0] + (s32)gCamera_UpdateScreenFlash_Buffer_12[0] + (s32)gCamera_UpdateScreenFlash_Buffer_13[0]) / 3);
        fog_b = 0U;
    } else if (cam->flags & 4) {
        s32 fog_near = (s32)gCamera_UpdateScreenFlash_Buffer_10[0] + ((s32)gRender_SkyColorBytes[0] * 0x78);
        s32 fog_far = (s32)gCamera_UpdateScreenFlash_Buffer_11[0] - ((s32)gRender_SkyColorBytes[0] * 0x78);

        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDB080000U;
        dl->lo = (u32)((fog_near << 16) | (fog_far & 0xFFFF));
        gCamera_UpdateScreenFlash_Buffer_16[0] = gStage_HeadColorsArray[0];
        gCamera_UpdateScreenFlash_Buffer_18[0] = gCamera_UpdateScreenFlash_Buffer_14[0];
        gCamera_UpdateScreenFlash_Buffer_17[0] = gCamera_UpdateScreenFlash_Buffer_15[0];
        fog_r = 0U;
        fog_g = 0U;
        fog_b = 0x40U;
    } else {
        if (cam->flags & 1) {
            s32 fog_near = (s32)gCamera_UpdateScreenFlash_Buffer_10[0] + ((s32)gRender_SkyColorBytes[0] * 0x78);
            s32 fog_far = (s32)gCamera_UpdateScreenFlash_Buffer_11[0] - ((s32)gRender_SkyColorBytes[0] * 0x78);

            fog_r = gMission_ResetTimerDigits_Buffer[0];
            fog_g = gCamera_UpdateScreenFlash_Buffer_12[0];
            fog_b = gCamera_UpdateScreenFlash_Buffer_13[0];
            dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xDB080000U;
            dl->lo = (u32)((fog_near << 16) | (fog_far & 0xFFFF));
            gCamera_UpdateScreenFlash_Buffer_16[0] = gStage_HeadColorsArray[0];
            gCamera_UpdateScreenFlash_Buffer_18[0] = gCamera_UpdateScreenFlash_Buffer_14[0];
            gCamera_UpdateScreenFlash_Buffer_17[0] = gCamera_UpdateScreenFlash_Buffer_15[0];
        }
        if (cam->flags & 8) {
            s32 fog_near = (s32)gCamera_UpdateScreenFlash_Buffer_2[0] + ((s32)gRender_FogColorBytes[0] * 0x78);
            s32 fog_far = (s32)gCamera_UpdateScreenFlash_Buffer_3[0] - ((s32)gRender_FogColorBytes[0] * 0x78);

            fog_r = gCamera_UpdateScreenFlash_Buffer_4[0];
            fog_g = gCamera_UpdateScreenFlash_Buffer_5[0];
            fog_b = gCamera_UpdateScreenFlash_Buffer_6[0];
            dl = Camera_AllocMainDlCmd(1U);
            dl->hi = 0xDB080000U;
            dl->lo = (u32)((fog_near << 16) | (fog_far & 0xFFFF));
            gCamera_UpdateScreenFlash_Buffer_16[0] = gCamera_UpdateScreenFlash_Buffer_7[0];
            gCamera_UpdateScreenFlash_Buffer_18[0] = gCamera_UpdateScreenFlash_Buffer_8[0];
            gCamera_UpdateScreenFlash_Buffer_17[0] = gCamera_UpdateScreenFlash_Buffer_9[0];
        }
    }

    dl = Camera_AllocMainDlCmd(1U);
    dl->hi = 0xF8000000U;
    dl->lo = ((u32)fog_r << 24) | ((u32)fog_g << 16) | ((u32)fog_b << 8) | 0xFFU;
}

f32 Camera_RandomShakeScalar(f32 amplitude) {
    s32 rand_val = guRandom();
    s32 hi_word = rand_val >> 16;

    if (rand_val < 0) {
        hi_word = (rand_val + 0xFFFF) >> 16;
    }
    return (f32)(rand_val - (hi_word << 16)) * 0.000015258789f * amplitude;
}

f32 Camera_RandomShakeSigned(f32 amplitude, f32 bias) {
    return Camera_RandomShakeScalar(amplitude) - bias;
}

void Camera_AddVec3Shake(void *vec, f32 amplitude, f32 bias) {
    Vec3f *v = vec;

    v->x += Camera_RandomShakeSigned(amplitude, bias);
    v->y += Camera_RandomShakeSigned(amplitude, bias);
    v->z += Camera_RandomShakeSigned(amplitude, bias);
}

static void Render_SetupViewportEntry(N64Viewport *vp, const CameraContext *cam, f32 scale_factor, s16 vscale_z, s16 vtrans_z, s32 apply_visor_wobble) {
    const s8 *wobble = Camera_GetVisorWobbleTable();

    vp->vscale_x = (s16)(s32)(2.0f * (scale_factor * (cam->view_max_x - cam->view_min_x)));
    vp->vscale_y = (s16)(s32)(2.0f * (scale_factor * (cam->view_max_y - cam->view_min_y)));
    vp->vscale_z = vscale_z;
    vp->vscale_pad = 0;

    if ((apply_visor_wobble != 0) && (cam->flags & 8)) {
        vp->vscale_x = (s16)(s32)((f32)vp->vscale_x + ((f32)((s32)wobble[gRender_SetupViewportEntry_Counter & 0x7F] + 0x80) * 0.078125f));
        vp->vscale_y = (s16)(s32)((f32)vp->vscale_y + ((f32)((s32)wobble[(gRender_SetupViewportEntry_Counter + 0x2AB) & 0x7F] + 0x80) * 0.0390625f));
    }

    vp->vtrans_x = (s16)(s32)(cam->offset_x * 4.0f);
    vp->vtrans_y = (s16)(s32)(cam->offset_y * 4.0f);
    vp->vtrans_z = vtrans_z;
    vp->vtrans_pad = 0;
}

void Camera_RenderSceneForViewport(void *camera, s32 viewport_flags) {
    CameraContext *cam = camera;
    f32 scale_factor = cam->scale_factor;

    if (cam->flags & 4) {
        gCamera_RenderSceneForViewport_Value = 15.0f;
        if (gOvl07_TickStage_Buffer_2[0] != 0U) {
            gCamera_RenderSceneForViewport_Value = 7.5f;
        }
    } else {
        gCamera_RenderSceneForViewport_Value = Camera_GetDefaultFarClip();
        cam->lod_bias = 2.0f;
    }

    cam->render_pos = cam->base_pos;
    cam->render_rot = cam->base_rot;

    if (cam->shake_intensity > 0.0f) {
        f32 pos_amp = 2.0f * cam->shake_intensity;
        f32 next_shake;

        Camera_AddVec3Shake(&cam->render_pos, pos_amp, pos_amp);
        Camera_AddVec3Shake(&cam->render_rot, cam->shake_intensity * 0.4f, cam->shake_intensity * 0.2f);
        next_shake = cam->shake_intensity - Camera_RandomShakeScalar(cam->shake_intensity * 0.25f);
        cam->shake_intensity = (next_shake < 0.0f) ? 0.0f : next_shake;
    }

    Player_SyncBodySpeed(cam);
    gRender_QueueOrDrawEntity_State = Render_BuildViewBillboardMatrix(viewport_flags);
    gCamera_BindSkyProjection_State = viewport_flags;
    gCamera_VisibleRoomHead = 0;
    gCamera_ShadowEntityHead = 0;
    gCamera_RenderSceneForViewport_Counter += 1U;

    if (cam->current_room != NULL) {
        RenderFrameContext *frame = Camera_GetFrameContext();
        f32 view_bounds[4];
        void *room_root = cam->current_room;
        GbiCmd *dl;

        view_bounds[0] = cam->view_min_x;
        view_bounds[1] = cam->view_max_x;
        view_bounds[2] = cam->view_min_y;
        view_bounds[3] = cam->view_max_y;

        Camera_SetFieldOfView(cam, cam->fov_y);
        Vec3_RotateAndScale(&cam->render_rot, &cam->inv_rot_mtx, &cam->view_mtx, scale_factor);
        Math_Matrix3x3TransformVec3(&cam->view_mtx, &cam->render_pos, &cam->transformed_pos);
        cam->neg_cam_pos.x = -cam->transformed_pos.x;
        cam->neg_cam_pos.y = -cam->transformed_pos.y;
        cam->neg_cam_pos.z = -cam->transformed_pos.z;

        Render_SetupViewportEntry(&frame->world_vp[viewport_flags], cam, scale_factor, 0x2FF, 0xFF, 1);
        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDC080008U;
        dl->lo = (u32)(uintptr_t)(&frame->world_vp[viewport_flags]);
        Camera_PushPerspectiveMatrix(&frame->sky_mtx[viewport_flags], &frame->world_persp_norm[viewport_flags], cam->fov_y, cam->aspect, 12.8f, gCamera_RenderSceneForViewport_Value * 64.0f, 1.0f);

        Render_SetupViewportEntry(&frame->hud_vp[viewport_flags], cam, scale_factor, 0x2EF, 0xFF, 1);
        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDC080008U;
        dl->lo = (u32)(uintptr_t)(&frame->hud_vp[viewport_flags]);
        Camera_PushPerspectiveMatrix(&frame->hud_mtx[viewport_flags], &frame->hud_persp_norm[viewport_flags], cam->fov_y, cam->aspect, 12.8f, gCamera_RenderSceneForViewport_Value * 64.0f, 1.0f);

        Render_SetupViewportEntry(&frame->ortho_vp[viewport_flags], cam, scale_factor, 0xFF, 0, 0);
        dl = Camera_AllocMainDlCmd(1U);
        dl->hi = 0xDC080008U;
        dl->lo = (u32)(uintptr_t)(&frame->ortho_vp[viewport_flags]);
        Camera_PushPerspectiveMatrix(&frame->ortho_mtx[viewport_flags], &frame->ortho_persp_norm[viewport_flags], cam->fov_y, cam->aspect, 0.64f, 64.0f, 1.0f);

        if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
            TwineMatrix4f *scratch_a = Camera_GetScratchMatrixA();
            TwineMatrix4f *scratch_b = Camera_GetScratchMatrixB();
            TwineMatrix4f *scratch_c = Camera_GetScratchMatrixC();
            u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
            s32 row;
            s32 col;
            RoomNode *vis_room;

            gAngle_Diff12Bit_State_2 = mtx_slot;
            gModelRender_DrawActor_State_13 = (s32)(uintptr_t)(&frame->mtx_pool[mtx_slot]);
            Matrix_SetRotationEulerF(scratch_a->m, cam->render_rot.z + 3.1415927f, -(cam->render_rot.y + 3.1415927f), cam->render_rot.x);
            guTranslateF(scratch_c->m, -cam->render_pos.x * 64.0f, -cam->render_pos.y * 64.0f, -cam->render_pos.z * 64.0f);
            guMtxCatF(scratch_c->m, scratch_a->m, scratch_b->m);

            for (row = 0; row < 4; row++) {
                for (col = 0; col < 4; col++) {
                    scratch_b->m[row][col] *= 0.8f;
                }
            }
            guMtxF2L(scratch_b->m, &frame->view_mtx[viewport_flags]);

            Light_ResetRoomVisibility(cam);
            if (cam->flags & 3) {
                Light_UpdateRoomLighting(Camera_VoidPtrAsVoidPtrPtr(room_root), view_bounds);
                Light_ClearRoomLightLists();
            }
            if (cam->flags & 4) {
                Light_RegisterDynamicSource((s32)(uintptr_t)(&cam->base_pos), Camera_VoidPtrAsVoidPtrPtr(room_root), view_bounds);
            }

            gCamera_RenderSceneForViewport_Counter += 1U;
            Math_SetGlobalMatrix(&cam->view_mtx);
            Math_SetGlobalTranslation(&cam->view_mtx);
            Camera_UpdateScreenFlash(cam);

            vis_room = Camera_GetVisibleRoomHead();
            while (vis_room != NULL) {
                Render_UpdateActorTintAndLight(vis_room);
                vis_room = vis_room->next;
            }

            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawForegroundOverlayActor(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawAlphaSortedPass(cam, NULL);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawAdditiveEffectPass(cam, NULL);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawTranslucentWorldPass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawParticlePass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawShadowAndDecalPass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawDeferredHighlightPass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawOutlinePass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawWaterAndEffectPass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_EndSceneRender();
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawOpaqueWorldPass(cam);
            Render_SetCycleType(cam, gCamera_UpdateScreenFlash_State);
            Render_DrawPortalEntities(cam);
            Render_ClearEffectPassFlags(cam);
            Render_SetupSkyPass(cam);
            Render_SetupOverlayPass(cam);
        }
    }
}

void Camera_BindWorldProjection(void) {
    RenderFrameContext *frame = Camera_GetFrameContext();
    GbiCmd *dl = Camera_AllocMainDlCmd(4U);
    s32 vp_idx = gCamera_BindSkyProjection_State;

    dl[0].hi = 0xDA380007U;
    dl[0].lo = Camera_K0ToPhys(&frame->sky_mtx[vp_idx]);
    dl[1].hi = 0xDA380005U;
    dl[1].lo = Camera_K0ToPhys(&frame->view_mtx[vp_idx]);
    dl[2].hi = 0xDC080008U;
    dl[2].lo = (u32)(uintptr_t)(&frame->world_vp[vp_idx]);
    dl[3].hi = 0xDB0E0000U;
    dl[3].lo = (u32)frame->world_persp_norm[vp_idx];
}

void Camera_BindOrthoProjection(void) {
    RenderFrameContext *frame = Camera_GetFrameContext();
    GbiCmd *dl = Camera_AllocMainDlCmd(4U);
    s32 vp_idx = gCamera_BindSkyProjection_State;

    dl[0].hi = 0xDA380007U;
    dl[0].lo = Camera_K0ToPhys(&frame->ortho_mtx[vp_idx]);
    dl[1].hi = 0xDA380005U;
    dl[1].lo = Camera_K0ToPhys(&frame->mtx_pool[1]);
    dl[2].hi = 0xDC080008U;
    dl[2].lo = (u32)(uintptr_t)(&frame->ortho_vp[vp_idx]);
    dl[3].hi = 0xDB0E0000U;
    dl[3].lo = (u32)frame->ortho_persp_norm[vp_idx];
}

void Camera_BindSkyProjection(void) {
    RenderFrameContext *frame = Camera_GetFrameContext();
    GbiCmd *dl = Camera_AllocMainDlCmd(4U);
    s32 vp_idx = gCamera_BindSkyProjection_State;

    dl[0].hi = 0xDA380007U;
    dl[0].lo = Camera_K0ToPhys(&frame->sky_mtx[vp_idx]);
    dl[1].hi = 0xDA380005U;
    dl[1].lo = Camera_K0ToPhys(&frame->mtx_pool[1]);
    dl[2].hi = 0xDC080008U;
    dl[2].lo = (u32)(uintptr_t)(&frame->world_vp[vp_idx]);
    dl[3].hi = 0xDB0E0000U;
    dl[3].lo = (u32)frame->world_persp_norm[vp_idx];
}

void Camera_PushClippedModelMatrix(void *actor, f32 scale) {
    CameraContext *cam = actor;
    RenderFrameContext *frame = Camera_GetFrameContext();
    s32 vp_idx = gCamera_BindSkyProjection_State;
    GbiCmd *dl = Camera_AllocMainDlCmd(1U);

    dl->hi = 0xDA380007U;
    dl->lo = Camera_K0ToPhys(&frame->sky_mtx[vp_idx]);

    if (gAngle_Diff12Bit_State_2 < (u32)gAngle_Diff12Bit_State_1) {
        TwineMatrix4f *scratch = Camera_GetScratchMatrixA();
        u32 mtx_slot = gAngle_Diff12Bit_State_2 + 1U;
        N64Mtx *n64_mtx;

        gAngle_Diff12Bit_State_2 = mtx_slot;
        n64_mtx = &frame->mtx_pool[mtx_slot];
        Camera_BuildEulerTransformMatrix(scratch->m, cam->render_rot.z + 3.1415927f, -(cam->render_rot.y + 3.1415927f + scale), cam->render_rot.x, 0.0f, 0.0f, 0.0f);
        guMtxF2L(scratch->m, n64_mtx);

        dl = Camera_AllocMainDlCmd(3U);
        dl[0].hi = 0xDA380005U;
        dl[0].lo = Camera_K0ToPhys(n64_mtx);
        dl[1].hi = 0xDB0E0000U;
        dl[1].lo = (u32)frame->world_persp_norm[vp_idx];
        dl[2].hi = 0xDA380003U;
        dl[2].lo = Camera_K0ToPhys(frame->mtx_pool);
    }
}

void Camera_BindHudProjection(void) {
    RenderFrameContext *frame = Camera_GetFrameContext();
    GbiCmd *dl = Camera_AllocMainDlCmd(4U);
    s32 vp_idx = gCamera_BindSkyProjection_State;

    dl[0].hi = 0xDA380007U;
    dl[0].lo = Camera_K0ToPhys(&frame->hud_mtx[vp_idx]);
    dl[1].hi = 0xDA380005U;
    dl[1].lo = Camera_K0ToPhys(&frame->view_mtx[vp_idx]);
    dl[2].hi = 0xDC080008U;
    dl[2].lo = (u32)(uintptr_t)(&frame->hud_vp[vp_idx]);
    dl[3].hi = 0xDB0E0000U;
    dl[3].lo = (u32)frame->hud_persp_norm[vp_idx];
}
