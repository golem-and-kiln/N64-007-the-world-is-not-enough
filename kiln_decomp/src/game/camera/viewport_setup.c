/* Modular unit camera/viewport_setup: Viewport_EmitDefaultScissor, Viewport_EmitCameraScissor, Viewport_EmitEntityScissor and helpers. */

#include "game_api.h"
#include "camera/camera_and_gbi.h"

static s32 Viewport_FloatCoordTo10Bit(f32 val);

void Viewport_EmitDefaultScissor(void) {
    GbiCmd *dl = Camera_AllocMainDlCmd(1U);

    dl->hi = 0xED000000U;
    dl->lo = (u32)((((s32)((f32)gViewport_ResetRdpPipeline_State_2 * 4.0f) & 0xFFF) << 12) | ((s32)((f32)gViewport_ResetRdpPipeline_State_1 * 4.0f) & 0xFFF));
}

void Viewport_EmitCameraScissor(void *camera) {
    CameraContext *cam = camera;
    GbiCmd *dl = Camera_AllocMainDlCmd(1U);
    s32 ul_x = (s32)((cam->view_min_x + cam->offset_x + cam->scissor_pad_x) * 4.0f) & 0xFFF;
    s32 ul_y = (s32)((cam->view_min_y + cam->offset_y + cam->scissor_pad_y) * 4.0f) & 0xFFF;
    s32 lr_x = (s32)(((cam->view_max_x + cam->offset_x) - cam->scissor_pad_x) * 4.0f) & 0xFFF;
    s32 lr_y = (s32)(((cam->view_max_y + cam->offset_y) - cam->scissor_pad_y) * 4.0f) & 0xFFF;

    dl->hi = (u32)((ul_x << 12) | ul_y) | 0xED000000U;
    dl->lo = (u32)((lr_x << 12) | lr_y);
}

void Viewport_EmitEntityScissor(void *actor, void *camera) {
    RoomNode *room = actor;
    CameraContext *cam = camera;
    RoomVisualHeader *vis = room->visual_hdr;
    f32 x0 = (vis->screen_min_x + cam->offset_x) - 8.0f;
    f32 y0 = (vis->screen_min_y + cam->offset_y) - 8.0f;
    f32 x1 = vis->screen_max_x + cam->offset_x + 8.0f;
    f32 y1 = vis->screen_max_y + cam->offset_y + 8.0f;
    f32 clip_x0 = cam->view_min_x + cam->offset_x + cam->scissor_pad_x;
    f32 clip_y0 = cam->view_min_y + cam->offset_y + cam->scissor_pad_y;
    f32 clip_x1 = (cam->view_max_x + cam->offset_x) - cam->scissor_pad_x;
    f32 clip_y1 = (cam->view_max_y + cam->offset_y) - cam->scissor_pad_y;

    if (x0 < clip_x0) {
        x0 = clip_x0;
    }
    if (clip_x1 < x1) {
        x1 = clip_x1;
    }
    if (y0 < clip_y0) {
        y0 = clip_y0;
    }
    if (clip_y1 < y1) {
        y1 = clip_y1;
    }

    if (gViewport_EmitEntityScissor_Flag != 0) {
        GbiCmd *dl = Camera_AllocMainDlCmd(1U);
        dl->hi = (u32)((((s32)(x0 * 4.0f) & 0xFFF) << 12) | ((s32)(y0 * 4.0f) & 0xFFF)) | 0xED000000U;
        dl->lo = (u32)((((s32)(x1 * 4.0f) & 0xFFF) << 12) | ((s32)(y1 * 4.0f) & 0xFFF));
    }
}

void Viewport_ResetRdpPipeline(void) {
    GbiCmd *dl = Camera_AllocMainDlCmd(6U);
    s32 max_x = (s32)gViewport_ResetRdpPipeline_State_2 - 1;
    s32 max_y = (s32)gViewport_ResetRdpPipeline_State_1 - 1;
    s32 color_fmt = 2;

    dl[0].hi = 0xE7000000U;
    dl[0].lo = 0U;
    dl[1].hi = 0xE3000A01U;
    dl[1].lo = 0x300000U;
    dl[2].hi = 0xE200001CU;
    dl[2].lo = 0x0F0A4000U;
    if (gRender_SetCycleType_Flag != 0) {
        color_fmt = (gHud_DrawSplitscreenBorders_Flag == 0) ? 3 : 2;
    }
    dl[3].hi = (u32)((color_fmt << 19) | (max_x & 0xFFF)) | 0xFF000000U;
    dl[3].lo = osVirtualToPhysical(Camera_GetFramebufferPtr(gRender_DrawFrameScene_State_3));
    dl[4].hi = 0xF7000000U;
    dl[4].lo = 0U;
    dl[5].hi = (u32)(((max_x & 0x3FF) << 14) | ((max_y & 0x3FF) * 4)) | 0xF6000000U;
    dl[5].lo = 0U;
}

void Viewport_EmitCameraClearAndScissor(void *camera) {
    CameraContext *cam = camera;
    GbiCmd *dl;
    s32 ul_x;
    s32 ul_y;
    s32 lr_x;
    s32 lr_y;
    u32 rect_hi;
    u32 rect_lo;
    s32 color_fmt = 2;

    if (cam->flags & 0x40) {
        Viewport_ResetRdpPipeline();
        return;
    }

    ul_x = (s32)(cam->offset_x + cam->view_min_x);
    ul_y = (s32)(cam->offset_y + cam->view_min_y);
    lr_x = (s32)((cam->offset_x + cam->view_max_x) - 1.0f);
    lr_y = (s32)((cam->offset_y + cam->view_max_y) - 1.0f);

    dl = Camera_AllocMainDlCmd(5U);
    dl[0].hi = 0xE7000000U;
    dl[0].lo = 0U;
    dl[1].hi = 0xFE000000U;
    dl[1].lo = osVirtualToPhysical(Camera_GetZBufferPtr());
    dl[2].hi = 0xE3000A01U;
    dl[2].lo = 0x300000U;
    dl[3].hi = 0xE200001CU;
    dl[3].lo = 0x0F0A4000U;
    dl[4].hi = (u32)((gViewport_ResetRdpPipeline_State_2 - 1) & 0xFFF) | 0xFF100000U;
    dl[4].lo = osVirtualToPhysical(Camera_GetZBufferPtr());

    rect_hi = (u32)(((lr_x & 0x3FF) << 14) | ((lr_y & 0x3FF) * 4)) | 0xF6000000U;
    rect_lo = (u32)(((ul_x & 0x3FF) << 14) | ((ul_y & 0x3FF) * 4));

    dl = Camera_AllocMainDlCmd(3U);
    dl[0].hi = 0xF7000000U;
    dl[0].lo = 0xFFFCFFFCU;
    dl[1].hi = rect_hi;
    dl[1].lo = rect_lo;
    if (gRender_SetCycleType_Flag != 0) {
        color_fmt = (gHud_DrawSplitscreenBorders_Flag == 0) ? 3 : 2;
    }
    dl[2].hi = (u32)((color_fmt << 19) | ((gViewport_ResetRdpPipeline_State_2 - 1) & 0xFFF)) | 0xFF000000U;
    dl[2].lo = osVirtualToPhysical(Camera_GetFramebufferPtr(gRender_DrawFrameScene_State_3));

    if ((gStageMenu_BootConfig != 0) && (cam->player_slot == 3) && (gHud_QueueTextMessage_State_2 == 3)) {
        dl = Camera_AllocMainDlCmd(2U);
        dl[0].hi = 0xF7000000U;
        dl[0].lo = 0U;
        dl[1].hi = rect_hi;
        dl[1].lo = rect_lo;
        return;
    }

    if (!(cam->flags & 0x20)) {
        u32 clear_color = 0U;

        if (gRender_SetCycleType_Flag != 0) {
            if (cam->flags & 2) {
                clear_color = (u32)((s32)gMission_ResetTimerDigits_Buffer[0] + (s32)gCamera_UpdateScreenFlash_Buffer_12[0] + (s32)gCamera_UpdateScreenFlash_Buffer_13[0]) << 16;
            } else {
                if (cam->flags & 1) {
                    clear_color = ((u32)gMission_ResetTimerDigits_Buffer[0] << 24) + ((u32)gCamera_UpdateScreenFlash_Buffer_12[0] << 16) + ((u32)gCamera_UpdateScreenFlash_Buffer_13[0] << 8);
                } else if (cam->flags & 4) {
                    clear_color = 0x4000U;
                }
                if (cam->flags & 8) {
                    clear_color = ((u32)gCamera_UpdateScreenFlash_Buffer_4[0] << 24) + ((u32)gCamera_UpdateScreenFlash_Buffer_5[0] << 16) + ((u32)gCamera_UpdateScreenFlash_Buffer_6[0] << 8);
                }
            }
        } else {
            u32 color16 = 0U;

            if (cam->flags & 2) {
                color16 = (u32)((((s32)gMission_ResetTimerDigits_Buffer[0] + (s32)gCamera_UpdateScreenFlash_Buffer_12[0] + (s32)gCamera_UpdateScreenFlash_Buffer_13[0]) / 3) * 8) & 0x7C0U;
            } else {
                if (cam->flags & 1) {
                    color16 = (u32)(((u32)gCamera_UpdateScreenFlash_Buffer_13[0] >> 2) & 0x3EU) | (((u32)gMission_ResetTimerDigits_Buffer[0] << 8) & 0xF800U) | (((u32)gCamera_UpdateScreenFlash_Buffer_12[0] * 8U) & 0x7C0U);
                }
                if (cam->flags & 4) {
                    color16 = 0x10U;
                }
                if (cam->flags & 8) {
                    color16 = (u32)(((u32)gCamera_UpdateScreenFlash_Buffer_6[0] >> 2) & 0x3EU) | (((u32)gCamera_UpdateScreenFlash_Buffer_4[0] << 8) & 0xF800U) | (((u32)gCamera_UpdateScreenFlash_Buffer_5[0] * 8U) & 0x7C0U);
                }
            }
            color16 = (color16 | 1U) & 0xFFFFU;
            clear_color = (color16 << 16) | color16;
        }

        dl = Camera_AllocMainDlCmd(2U);
        dl[0].hi = 0xF7000000U;
        if (gAi_ExplosionPlayerBits[0] != 0U) {
            dl[0].lo = (cam->flags & 0x40) ? 0U : clear_color;
        } else {
            dl[0].lo = 0U;
        }
        dl[1].hi = rect_hi;
        dl[1].lo = rect_lo;
    }
}

static s32 Viewport_FloatCoordTo10Bit(f32 val) {
    if (val >= 2.1474836e9f) {
        return ((s32)(val - 2.1474836e9f) | (s32)0x80000000U) & 0x3FF;
    }
    return (s32)val & 0x3FF;
}

void Viewport_EmitFramebufferClear(void *camera) {
    CameraContext *cam = camera;

    if (cam->flags & 0x10) {
        GbiCmd *dl;
        s32 y_top;
        s32 y_bot_m1;
        s32 y_top_p2;
        s32 y_bot;
        s32 y_bot_m2;

        Viewport_EmitDefaultScissor();

        dl = Camera_AllocMainDlCmd(6U);
        dl[0].hi = 0xE7000000U;
        dl[0].lo = 0U;
        dl[1].hi = 0xE3000A01U;
        dl[1].lo = 0x300000U;
        dl[2].hi = 0xE200001CU;
        dl[2].lo = 0x0F0A4000U;
        dl[3].hi = 0xF7000000U;
        dl[3].lo = 0U;

        y_top = Viewport_FloatCoordTo10Bit(cam->offset_y + cam->view_min_y);
        dl[4].hi = (u32)(((gViewport_ResetRdpPipeline_State_2 - 1) & 0x3FF) << 14) | (u32)(y_top * 4) | 0xF6000000U;
        dl[4].lo = 0U;

        y_bot_m1 = Viewport_FloatCoordTo10Bit((cam->offset_y + cam->view_max_y) - 1.0f);
        dl[5].hi = (u32)(((gViewport_ResetRdpPipeline_State_2 - 1) & 0x3FF) << 14) | (u32)(((gViewport_ResetRdpPipeline_State_1 - 1) & 0x3FF) * 4) | 0xF6000000U;
        dl[5].lo = (u32)(y_bot_m1 * 4);

        dl = Camera_AllocMainDlCmd(12U);
        dl[0].hi = 0xE7000000U;
        dl[0].lo = 0U;
        dl[1].hi = 0xE3000A01U;
        dl[1].lo = 0U;
        dl[2].hi = 0xFCFFFFFFU;
        dl[2].lo = 0xFFFDF6FBU;
        dl[3].hi = 0xE200001CU;
        dl[3].lo = 0x005040C0U;
        dl[4].hi = 0xFA000000U;
        dl[4].lo = 0x80U;
        dl[5].hi = 0xD9C0F9FAU;
        dl[5].lo = 0U;
        dl[6].hi = 0xD9FFFFFFU;
        dl[6].lo = 0x00200004U;
        dl[7].hi = 0xE7000000U;
        dl[7].lo = 0U;
        dl[8].hi = 0xE3001001U;
        dl[8].lo = 0x8000U;
        dl[9].hi = 0xD7000002U;
        dl[9].lo = 0x80008000U;

        y_top_p2 = Viewport_FloatCoordTo10Bit(cam->offset_y + cam->view_min_y + 2.0f);
        dl[10].hi = (u32)((((u16)gViewport_ResetRdpPipeline_State_2 & 0x3FFU) << 14) | (u32)(y_top_p2 * 4)) | 0xF6000000U;
        dl[10].lo = (u32)(y_top * 4);

        y_bot = Viewport_FloatCoordTo10Bit(cam->offset_y + cam->view_max_y);
        y_bot_m2 = Viewport_FloatCoordTo10Bit((cam->offset_y + cam->view_max_y) - 2.0f);
        dl[11].hi = (u32)((((u16)gViewport_ResetRdpPipeline_State_2 & 0x3FFU) << 14) | (u32)(y_bot * 4)) | 0xF6000000U;
        dl[11].lo = (u32)(y_bot_m2 * 4);
    }
}
