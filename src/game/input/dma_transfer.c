/* Modular unit input/dma_transfer: Dma_DispatchNextBatchItem, Dma_AsyncThreadMain, Dma_QueueTransferList and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

s32 Dma_DispatchNextBatchItem(void) {
    InputDmaAsyncState *dma = Input_GetDmaAsyncState();
    InputDmaBatchItem *item;

    if (dma->current_index >= dma->total_count) {
        return 0;
    }
    dma->current_index++;
    item = &dma->items[dma->current_index - 1];
    osPiStartDma(
        &gDma_DispatchNextBatchItem_Block,
        0,
        0,
        item->dev_addr,
        item->vaddr,
        item->nbytes,
        &gBoot_IdleThread_Block_1);
    return 1;
}

void Dma_AsyncThreadMain(void) {
    InputDmaAsyncState *dma = Input_GetDmaAsyncState();

    osCreateMesgQueue(&gDma_RomReadSync_RomBlock, Input_PtrToMesgSlot(&gDma_AsyncThreadMain_Block_1), 8);
    osCreateMesgQueue(&gBoot_IdleThread_Block_1, Input_PtrToMesgSlot(&gDma_AsyncThreadMain_Block_2), 1);
    dma->active = 0;
    while (TRUE) {
        osRecvMesg(&gBoot_IdleThread_Block_1, NULL, 1);
        if (dma->active != 0) {
            if ((Dma_DispatchNextBatchItem() & 0xFF) == 0) {
                dma->active = 0;
                osSendMesg(dma->notify_queue, NULL, 1);
            }
        } else {
            osSendMesg(&gDma_RomReadSync_RomBlock, NULL, 1);
        }
    }
}

s32 Dma_QueueTransferList(s32 list_ptr, u16 count, s32 notify_queue) {
    InputDmaAsyncState *dma = Input_GetDmaAsyncState();

    if (count != 0) {
        dma->items = (OpaquePtr)(uintptr_t)(u32)(list_ptr);
        dma->total_count = count;
        dma->notify_queue = (OpaquePtr)(uintptr_t)(u32)(notify_queue);
        dma->current_index = 0;
        dma->active = 1;
        Dma_DispatchNextBatchItem();
    }
    return 1;
}

void Dma_StartAsyncSystem(void) {
    osCreatePiManager(0x96, &gDma_StartAsyncSystem_Block_3, (OpaquePtr)(&gDma_StartAsyncSystem_Block_2), 8);
    osCreateThread(
        &gDma_StartAsyncSystem_Block_1,
        6,
        Input_MakeThreadEntry(Dma_AsyncThreadMain),
        NULL,
        gAudioEngine_Init_Buffer_3,
        0x79);
    osStartThread(&gDma_StartAsyncSystem_Block_1);
}

void Dma_RomReadSync(u8 *dst, s32 rom_addr, u32 size) {
    InputOsIoMesg io_mesg;
    u8 *cur_dst = dst;
    s32 cur_rom = rom_addr;
    u32 remaining = size;

    osInvalDCache(cur_dst, (s32)remaining);
    while (remaining != 0U) {
        u32 chunk = (remaining < 0x1001U) ? remaining : 0x1000U;

        osPiStartDma(&io_mesg, 0, 0, (u32)cur_rom, cur_dst, chunk, &gDma_RomReadSync_RomBlock);
        cur_rom += (s32)chunk;
        cur_dst += chunk;
        remaining -= chunk;
        osRecvMesg(&gDma_RomReadSync_RomBlock, NULL, 1);
        osYieldThread();
    }
}

void Dma_RomReadAligned(s32 dst_addr, s32 rom_addr, u32 size) {
    u8 scratch[16];
    u8 *cur_dst = (OpaquePtr)(uintptr_t)(u32)(dst_addr);
    s32 cur_rom = rom_addr;
    u32 remaining = size;

    if (remaining == 0U) {
        return;
    }
    {
        s32 rom_odd = cur_rom & 1;
        u32 dst_misalign = (u32)dst_addr & 7U;

        if ((rom_odd != 0) || (dst_misalign != 0U)) {
            u32 read_bytes = 8U - dst_misalign;
            u32 copy_bytes;

            if (remaining < read_bytes) {
                read_bytes = remaining;
            }
            Dma_RomReadSync(scratch, cur_rom - rom_odd, (read_bytes + (u32)rom_odd + 1U) & ~1U);
            copy_bytes = dst_misalign;
            if (copy_bytes == 0U) {
                copy_bytes = 8U;
            }
            if (remaining < copy_bytes) {
                copy_bytes = remaining;
            }
            memcpy(cur_dst, &scratch[rom_odd], copy_bytes);
            cur_rom += (s32)(copy_bytes + (u32)rom_odd);
            cur_dst += copy_bytes;
            remaining -= copy_bytes;
        }
    }
    {
        u32 even_bytes = remaining & ~1U;

        if (even_bytes != 0U) {
            Dma_RomReadSync(cur_dst, cur_rom, even_bytes);
            cur_rom += (s32)even_bytes;
            cur_dst += even_bytes;
        }
    }
    if ((remaining & 1U) != 0U) {
        Dma_RomReadSync(scratch, cur_rom, 2U);
        *cur_dst = scratch[0];
    }
}
