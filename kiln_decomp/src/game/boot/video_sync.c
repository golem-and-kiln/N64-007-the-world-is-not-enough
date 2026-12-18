/* Modular unit boot/video_sync: Video_WaitRetraceAndMeasure, Video_SetBlankAndSync, Video_ResetDisplayAndBuffers and helpers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"


void Render_WriteTimePair(void *out_hi_ptr, void *out_lo_ptr, u64 value) {
    u32 *out_hi = out_hi_ptr;
    u32 *out_lo = out_lo_ptr;

    *out_hi = (u32)(value >> 32);
    *out_lo = (u32)value;
}

void Video_WaitRetraceAndMeasure(void) {
    u64 start_time;
    u64 end_time;
    u64 elapsed;

    while (osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 0) == 0) {
    }
    osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
    start_time = osGetTime();
    osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
    end_time = osGetTime();
    elapsed = end_time - start_time;

    if (gOsTvType == 0) {
        elapsed = ((elapsed * 5ULL) + 3ULL) / 6ULL;
    }

    Render_WriteTimePair(&gRender_BuildAndSubmitFrame_Block_1, &gRender_BuildAndSubmitFrame_Block_2, elapsed);
}

void Video_SetBlankAndSync(s32 black_flag) {
    s32 i;

    osViBlack((u8)(black_flag & 0xFF));
    while (osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 0) == 0) {
    }
    for (i = 0; i < 4; i++) {
        osRecvMesg(&gVideo_SetBlankAndSync_Block, NULL, 1);
    }
}

void Video_ResetDisplayAndBuffers(void) {
    void *raw_fbs = &gCamera_FramebufferPtr;
    BootDisplayBufferEntry *fbs = raw_fbs;
    void *raw_modes = &gVideo_ResetDisplayAndBuffers_Block;
    BootViModeConfig *modes = raw_modes;
    s32 prev_fb_idx;
    u8 flags;

    osWritebackDCacheAll();
    Scheduler_FlushTaskQueue();
    Video_SetBlankAndSync(1);
    gRender_DrawFrameScene_State_1 = 0;
    gGame_MainLoopTick_State_6 = 0;
    Video_ClearFramebuffers(0);

    prev_fb_idx = gRender_DrawFrameScene_State_3 - 1;
    if (prev_fb_idx < 0) {
        prev_fb_idx += (s32)gRender_DrawFrameScene_State_4;
    }
    osViSwapBuffer(fbs[prev_fb_idx].fb);

    flags = (gHud_DrawSplitscreenBorders_Flag != 0) ? 1 : 0;
    if (gRender_SetCycleType_Flag != 0) {
        flags |= 2;
    }

    if (flags != gDisplayList_AllocBuffers_Buffer[0]) {
        u32 special_features = 0x5A;
        void *vi_mode;

        gDisplayList_AllocBuffers_Buffer[0] = flags;
        if (gHud_DrawSplitscreenBorders_Flag == 0) {
            gViewport_ResetRdpPipeline_State_2 = 0x140;
            gViewport_ResetRdpPipeline_State_1 = 0xF0;
            if (gRender_SetCycleType_Flag != 0) {
                special_features = 0x9A;
                vi_mode = &modes[gBoot_InitSystemAndMemory_Buffer_2[0]];
            } else {
                vi_mode = &modes[gBoot_InitSystemAndMemory_Buffer_1[0]];
            }
        } else {
            vi_mode = &gBoot_InitSystemAndMemory_Block_2;
            gViewport_ResetRdpPipeline_State_2 = 0x140;
            gViewport_ResetRdpPipeline_State_1 = 0x1E0;
        }
        osViSetMode(vi_mode);
        osViSetSpecialFeatures(special_features);
    }

    Video_SetBlankAndSync(0);
}

void Video_ClearFramebuffers(s32 clear_mode) {
    s32 fb_bytes = (gVideo_ClearFramebuffers_Flag != 0) ? (s32)BOOT_EXPANSION_FB_SIZE : (s32)BOOT_STANDARD_FB_SIZE;
    void *raw_fbs = &gCamera_FramebufferPtr;
    BootDisplayBufferEntry *fbs = raw_fbs;
    u32 i;

    for (i = 0; i < (u32)(u16)gRender_DrawFrameScene_State_4; i++) {
        memset(fbs[i].fb, clear_mode & 0xFF, (u32)fb_bytes);
    }
}
