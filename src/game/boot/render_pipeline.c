/* Modular unit boot/render_pipeline: Render_BuildAndSubmitFrame, Render_SetupPlayerViewport, Render_DrawFrameScene and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

static void Boot_RestoreInterruptMask(s32 saved_mask);
static u64 Render_ReadTimePair(u32 hi, u32 lo);

#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#endif
static void Boot_RestoreInterruptMask(s32 saved_mask) {
    __osRestoreInt(saved_mask);
}
#ifdef __clang__
#pragma clang diagnostic pop
#endif

static u64 Render_ReadTimePair(u32 hi, u32 lo) {
    return ((u64)hi << 32) | (u64)lo;
}

void Render_PushGfxCmdAt(void **cursor_slot, u32 w0, u32 w1) {
    GfxCmd *dl = *cursor_slot;

    dl->w0 = w0;
    dl->w1 = w1;
    dl++;
    *cursor_slot = dl;
}

void Render_BuildAndSubmitFrame(void) {
    u64 prev_time = Render_ReadTimePair((u32)gGame_ResetFrameTimer_Block_5, gGame_ResetFrameTimer_Block_6);
    u64 now = osGetTime();
    u64 delta = now - prev_time;
    u64 accum;
    u64 frame_ticks;
    u64 max_accum;
    u64 step_ticks;
    u64 loop_start;
    u32 sub_step = 0;

    Render_WriteTimePair(&gGame_ResetFrameTimer_Block_3, &gGame_ResetFrameTimer_Block_4, delta);
    now = osGetTime();
    Render_WriteTimePair(&gGame_ResetFrameTimer_Block_5, &gGame_ResetFrameTimer_Block_6, now);

    accum = Render_ReadTimePair((u32)gGame_ResetFrameTimer_Block_1, gGame_ResetFrameTimer_Block_2) + delta;
    frame_ticks = Render_ReadTimePair((u32)gRender_BuildAndSubmitFrame_Block_1, gRender_BuildAndSubmitFrame_Block_2);

    max_accum = (gRender_BuildAndSubmitFrame_Flag != 0) ? (frame_ticks * 8ULL) : (frame_ticks * 2ULL);
    if (max_accum < accum) {
        accum = max_accum;
    }
    Render_WriteTimePair(&gGame_ResetFrameTimer_Block_1, &gGame_ResetFrameTimer_Block_2, accum);

    loop_start = osGetTime();
    Render_WriteTimePair(&gRender_DrawFrameScene_Block_6, &gRender_DrawFrameScene_Block_7, loop_start);
    step_ticks = frame_ticks * 2ULL;

    while (accum >= step_ticks) {
        u64 cur_time;

        accum -= step_ticks;
        Render_WriteTimePair(&gGame_ResetFrameTimer_Block_1, &gGame_ResetFrameTimer_Block_2, accum);
        Mission_ResetStageProgress();
        if (gAnim_InitActorRig_Buffer[0] == 1) {
            Cutscene_Tick();
        }
        Actor_UpdateAll((sub_step != 0U) ? 1 : 0);
        sub_step++;

        cur_time = osGetTime();
        if ((u64)sub_step * step_ticks < (cur_time - loop_start)) {
            break;
        }
        gRender_BuildAndSubmitFrame_Counter++;
    }

    Actor_ClearPickupReadyFlags();
    Mission_AdvanceFrameCounters();
}

void Render_SetupPlayerViewport(s32 red, s32 green, s32 blue, s32 alpha_or_cam, u8 fade_alpha) {
    void *raw_cams = &gAi_CameraArray;
    Camera **cams = raw_cams;
    Camera *cam = cams[green];
    s32 x0 = (s32)(cam->vp_offset_x + cam->vp_left);
    s32 y0 = (s32)(cam->vp_offset_y + cam->vp_top);
    s32 x1 = (s32)((cam->vp_offset_x + cam->vp_right) - 1.0f);
    s32 y1 = (s32)((cam->vp_offset_y + cam->vp_bottom) - 1.0f);
    void *dl_cursor;

    Viewport_EmitCameraScissor(cams[green]);
    dl_cursor = (OpaquePtr)(uintptr_t)(u32)(gCamera_MainDlCmd);
    Render_PushGfxCmdAt(&dl_cursor, 0xE3000A01U, 0U);
    Render_PushGfxCmdAt(&dl_cursor, 0xFCFFFFFFU, 0xFFFDF6FBU);
    Render_PushGfxCmdAt(&dl_cursor, 0xE200001CU, 0x00504340U);
    Render_PushGfxCmdAt(&dl_cursor, 0xFA000000U,
                        ((u32)(blue & 0xFF) << 24) | ((u32)(alpha_or_cam & 0xFF) << 16) |
                            ((u32)fade_alpha << 8) | (u32)(red & 0xFF));
    Render_PushGfxCmdAt(&dl_cursor, 0xD9C0F9FAU, 0U);
    Render_PushGfxCmdAt(&dl_cursor, 0xD9FFFFFFU, 0x00200004U);
    Render_PushGfxCmdAt(&dl_cursor, 0xE7000000U, 0U);
    Render_PushGfxCmdAt(&dl_cursor, 0xE3001001U, 0x00008000U);
    Render_PushGfxCmdAt(&dl_cursor, 0xD7000002U, 0x80008000U);
    Render_PushGfxCmdAt(&dl_cursor,
                        (u32)(((x1 & 0x3FF) << 14) | ((y1 & 0x3FF) << 2) | 0xF6000000U),
                        (u32)(((x0 & 0x3FF) << 14) | ((y0 & 0x3FF) << 2)));
    gCamera_MainDlCmd = (s32)(uintptr_t)(dl_cursor);
}

s32 Render_DrawFrameScene(void) {
    void *raw_ctxs = &gRender_DrawFrameScene_Block_5;
    RenderFrameContext **ctxs = raw_ctxs;
    RenderFrameContext *frame_ctx = ctxs[gRender_DrawFrameScene_State_3];
    void *raw_cams = &gAi_CameraArray;
    Camera **cams = raw_cams;
    void *raw_fbs = &gCamera_FramebufferPtr;
    BootDisplayBufferEntry *fbs = raw_fbs;
    void *raw_done_times = &gRender_DrawFrameScene_Block_2;
    RenderTimePair *submit_times = raw_done_times;
    void *raw_dur_times = &gRender_DrawFrameScene_Block_3;
    RenderTimePair *frame_durations = raw_dur_times;
    GfxCmd *dl_base = frame_ctx->work.main_dl_base;
    s32 did_clear = 0;
    s32 cam_idx;

    gCamera_FrameContext = (u32)(uintptr_t)(&frame_ctx->work);
    gInput_DisplayListCursor = (u32)(uintptr_t)(&frame_ctx->work.vtx_buffer);
    gCamera_SkyDlCmd = (u32)(uintptr_t)(&frame_ctx->work.light_buffer);
    gCamera_OverlayPreDlCmd = (u32)(uintptr_t)(&frame_ctx->work.overlay_dl_buffer);
    gCamera_OverlayPostDlCmd = (u32)(uintptr_t)(&frame_ctx->work.hud_dl_buffer);
    kConstFloat_Camera_1D78 += 1.0f;
    gCamera_MainDlCmd = (s32)(uintptr_t)(dl_base);

    if (dl_base != NULL) {
        Render_WriteTimePair(&gRender_DrawFrameScene_Block_6, &gRender_DrawFrameScene_Block_7, osGetTime());
        Render_BeginFrameMatrices();

        if (gStageMenu_HiResModeWords == 0) {
            Viewport_ResetRdpPipeline();
        } else {
            gRender_DrawFrameScene_State_5 = 0;

            for (cam_idx = 0; cam_idx < 6; cam_idx++) {
                Camera *cam = cams[cam_idx];
                RenderFrameWorkArea *work = (OpaquePtr)(uintptr_t)(u32)(gCamera_FrameContext);

                work->vtx_cursor = (OpaquePtr)(uintptr_t)(u32)(gInput_DisplayListCursor);
                work->light_cursor = (OpaquePtr)(uintptr_t)(u32)(gCamera_SkyDlCmd);
                work->overlay_dl_cursor = (OpaquePtr)(uintptr_t)(u32)(gCamera_OverlayPreDlCmd);
                work->hud_dl_cursor = (OpaquePtr)(uintptr_t)(u32)(gCamera_OverlayPostDlCmd);

                gRender_DrawFrameScene_State_2 = -1;
                gRender_DrawFrameScene_Flag_2 = -1;
                gRender_DrawFrameScene_Flag_3 = -1;
                gRender_SetCycleType_State = -1;

                if (cam == NULL) {
                    continue;
                }

                {
                    f32 alpha_clamped = (cam->fade_alpha < 0.0f) ? 0.0f : cam->fade_alpha;
                    s32 fade_byte = (s32)(alpha_clamped * 255.0f);

                    cam->fade_byte = fade_byte;
                }
                Viewport_EmitDefaultScissor();

                if (cam->render_flags & CAMERA_FLAG_CLEAR_ACTIVE) {
                    if (did_clear == 0) {
                        Viewport_EmitCameraClearAndScissor(cam);
                    }
                    cam->clear_frames--;
                    did_clear = 1;
                    if (cam->clear_frames < 0) {
                        cam->render_flags &= ~CAMERA_FLAG_CLEAR_ACTIVE;
                    }
                } else {
                    u32 cam_bit = 1U << cam_idx;

                    if (gRender_DrawFrameScene_Buffer_2[0] & cam_bit) {
                        Viewport_EmitCameraClearAndScissor(cam);
                    }
                    if (gAi_MaskCameraVisFlags[0] & cam_bit) {
                        Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)&gRender_DrawFrameScene_Block_1);
                        Render_DrawViewportFrame(cam, cam_idx, 5);
                    }
                    if (gRender_DrawFrameScene_Buffer_1[0] & cam_bit) {
                        Render_PushGfxCmd(0xDE000000U, (u32)(uintptr_t)&gRender_DrawFrameScene_Block_1);
                        Camera_RenderSceneForViewport(cam, cam_idx);
                    }
                    if (gAi_MaskCameraVisFlags[0] & cam_bit) {
                        s32 pass;
                        Viewport_EmitCameraScissor(cam);
                        for (pass = 4; pass >= 0; pass--) {
                            Render_DrawViewportFrame(cam, cam_idx, pass);
                        }
                    }
                }

                {
                    u32 cam_bit = 1U << cam_idx;
                    if ((gAi_ExplosionPlayerBits[0] & cam_bit) || (gRender_DrawFrameScene_Buffer_1[0] & cam_bit)) {
                        if (cam->flash_alpha > 0.01f) {
                            s32 flash_byte = (s32)(cam->flash_alpha * 255.0f);

                            if (cam->render_flags & CAMERA_FLAG_LIGHT_TINT) {
                                Render_SetupPlayerViewport(flash_byte & 0xFF, cam_idx, 0, 0xFF, 0);
                            } else {
                                Render_SetupPlayerViewport(flash_byte & 0xFF, cam_idx, 0xFF, 0xFF, 0xFF);
                            }
                            cam->flash_alpha *= 0.9f;
                        } else {
                            cam->flash_alpha = 0.0f;
                        }

                        if (cam->fade_byte != 0xFF) {
                            Render_SetupPlayerViewport((0xFF - cam->fade_byte) & 0xFF, cam_idx, 0, 0, 0);
                        }
                        Viewport_EmitFramebufferClear(cam);
                    }
                }
            }
        }

        ModelAsset_UnloadUnusedBanks(0);

        {
            GfxCmd *dl_end = (OpaquePtr)(uintptr_t)(u32)(gCamera_MainDlCmd);
            s32 dl_writeback_bytes = (s32)((uintptr_t)(dl_end + 2) - (uintptr_t)&frame_ctx->work);

            Render_PushGfxCmd(0xE9000000U, 0U);
            Render_PushGfxCmd(0xDF000000U, 0U);

            osWritebackDCache(&frame_ctx->work, dl_writeback_bytes);
            osWritebackDCache(
                &frame_ctx->work,
                (s32)((uintptr_t)(OpaquePtr)(uintptr_t)(u32)(gInput_DisplayListCursor) - (uintptr_t)&frame_ctx->work.vtx_buffer));
            osWritebackDCache(
                &frame_ctx->work,
                (s32)((uintptr_t)(OpaquePtr)(uintptr_t)(u32)(gCamera_SkyDlCmd) - (uintptr_t)&frame_ctx->work.light_buffer));
            osWritebackDCache(
                &frame_ctx->work,
                (s32)((uintptr_t)(OpaquePtr)(uintptr_t)(u32)(gCamera_OverlayPreDlCmd) - (uintptr_t)&frame_ctx->work.overlay_dl_buffer));
            osWritebackDCache(
                &frame_ctx->work,
                (s32)((uintptr_t)(OpaquePtr)(uintptr_t)(u32)(gCamera_OverlayPostDlCmd) - (uintptr_t)&frame_ctx->work.hud_dl_buffer));

            frame_ctx->dl_start = frame_ctx->work.main_dl_base;
            frame_ctx->dl_bytes = (s32)(((uintptr_t)(OpaquePtr)(uintptr_t)(u32)(gCamera_MainDlCmd) -
                                         (uintptr_t)frame_ctx->work.main_dl_base) &
                                        ~7U);
        }

        if (gRender_DrawFrameScene_Counter_1 != gRender_DrawFrameScene_Counter_2) {
            s32 prev_idx;
            u64 done_time;
            u64 start_time;

            Scheduler_WaitGfxTaskDone();
            osRecvMesg(&gRender_DrawFrameScene_Block_4, NULL, 1);

            prev_idx = gRender_DrawFrameScene_State_3 - 1;
            if (prev_idx < 0) {
                prev_idx += (s32)gRender_DrawFrameScene_State_4;
            }
            osViSwapBuffer(fbs[prev_idx].fb);

            done_time = osGetTime();
            start_time = Render_ReadTimePair(submit_times[prev_idx].hi, submit_times[prev_idx].lo);
            Render_WriteTimePair(&frame_durations[prev_idx].hi, &frame_durations[prev_idx].lo,
                                 done_time - start_time);

            switch ((ViSwapMode)gRender_DrawFrameScene_Flag_1) {
                case VI_SWAP_DRAIN_AND_WAIT:
                    while (osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 0) == 0) {
                    }
                    while (gGame_MainLoopTick_State_6 < (gRender_DrawFrameScene_State_1 + 1)) {
                        osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
                    }
                    osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
                    break;
                case VI_SWAP_TRIPLE_WAIT:
                    while (gGame_MainLoopTick_State_6 < (gRender_DrawFrameScene_State_1 + 2)) {
                        osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
                    }
                    break;
                case VI_SWAP_DOUBLE_BUFFER:
                default: {
                    u32 saved_int;
                    while (gGame_MainLoopTick_State_6 < (gRender_DrawFrameScene_State_1 + 2)) {
                        osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
                    }
                    saved_int = (u32)__osDisableInt();
                    __osViSwapContext();
                    Boot_RestoreInterruptMask((s32)saved_int);
                    break;
                }
            }

            gRender_DrawFrameScene_State_1 = gGame_MainLoopTick_State_6;
            gRender_DrawFrameScene_Counter_2++;
        }

        if (gBoot_MainThread_Flag == 0) {
            s32 cur_idx = gRender_DrawFrameScene_State_3;

            Render_WriteTimePair(&submit_times[cur_idx].hi, &submit_times[cur_idx].lo, osGetTime());
            Scheduler_SubmitGfxTask((s32)(uintptr_t)(frame_ctx));
            gRender_DrawFrameScene_Counter_1++;
            gRender_DrawFrameScene_State_3++;
            if (gRender_DrawFrameScene_State_3 >= (s16)gRender_DrawFrameScene_State_4) {
                gRender_DrawFrameScene_State_3 = 0;
            }
        }
    }

    return 0;
}

void Render_ResetVertexCounters(void) {
    void *raw_ctxs = &gRender_DrawFrameScene_Block_5;
    RenderFrameContext **ctxs = raw_ctxs;
    s32 i;

    for (i = 0; i < 3; i++) {
        ctxs[i]->work.main_dl_base = NULL;
        ctxs[i]->work.mtx_pool = NULL;
    }
}

void Render_ConfigurePoolLimits(void) {
    void *raw_ctxs = &gRender_DrawFrameScene_Block_5;
    RenderFrameContext **ctxs = raw_ctxs;
    u32 i;

    if (gStageMenu_BootConfig != 0) {
        gRender_ConfigurePoolLimits_State_2 = 0x640;
        gRender_ConfigurePoolLimits_State_1 = 0x1388;
    } else {
        gRender_ConfigurePoolLimits_State_2 = 0x190;
        gRender_ConfigurePoolLimits_State_1 = (gAi_ApplyCollisionStep_State == 0x24) ? 0xE74 : 0xBB8;
    }

    gAngle_Diff12Bit_State_1 = gRender_ConfigurePoolLimits_State_2 - 1;
    for (i = 0; i < (u32)(u16)gRender_DrawFrameScene_State_4; i++) {
        ctxs[i]->work.main_dl_base =
            (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged((u32)(gRender_ConfigurePoolLimits_State_1 * 8), RENDER_POOL_ALLOC_TAG));
        ctxs[i]->work.mtx_pool =
            (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged((u32)(gRender_ConfigurePoolLimits_State_2 << 6), RENDER_POOL_ALLOC_TAG));
    }
}
