/* Modular unit boot/display_lists: DisplayList_AllocBuffers. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

void DisplayList_AllocBuffers(void) {
    s32 cmd_count = (gVideo_ClearFramebuffers_Flag != 0) ? 0x4000 : 0x800;
    s32 byte_size = cmd_count * 8;
    void *fifo_buf = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocFromArena((u32)byte_size, 0));
    void *raw_ctxs = &gRender_DrawFrameScene_Block_5;
    RenderFrameContext **ctxs = raw_ctxs;
    u8 *fifo_bytes = fifo_buf;
    s32 i;

    gDisplayList_AllocBuffers_State = (u32)(uintptr_t)(fifo_buf);
    for (i = 0; i < 3; i++) {
        RenderFrameContext *ctx = ctxs[i];

        if (ctx != NULL) {
            ctx->active_flag = 1;
            ctx->pad_04 = 0;
            ctx->ucode_boot = &gAudio_RspUcodeBootStart;
            ctx->ucode_boot_size = BOOT_UCODE_BOOT_SIZE;
            ctx->ucode_text = &gAudio_RspUcodeBootEnd;
            ctx->ucode_data = &gDisplayList_AllocBuffers_Block_1;
            ctx->ucode_text_size = 0x1000;
            ctx->ucode_data_size = 0x800;
            ctx->dram_stack = &gDisplayList_AllocBuffers_Block_3;
            ctx->dram_stack_size = 0x400;
            ctx->output_buff = fifo_buf;
            ctx->output_buff_end = &fifo_bytes[byte_size];
            ctx->yield_data_ptr = &gDisplayList_AllocBuffers_Block_2;
            ctx->yield_data_size = 0xC00;
        }
    }

    gRender_DrawFrameScene_State_3 = 0;
    gDisplayList_AllocBuffers_Buffer[0] = 0xFF;
}
