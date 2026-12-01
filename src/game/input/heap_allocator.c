/* Modular unit input/heap_allocator: Heap_InitMutex, Heap_Lock, Heap_Unlock and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Heap_InitMutex(void) {
    osCreateMesgQueue(&gHeap_Lock_Block, Input_PtrToMesgSlot(&gHeap_InitMutex_Block), 1);
    osSendMesg(&gHeap_Lock_Block, NULL, 0);
}

void Heap_Lock(void) {
    osRecvMesg(&gHeap_Lock_Block, NULL, 1);
}

void Heap_Unlock(void) {
    osSendMesg(&gHeap_Lock_Block, NULL, 0);
}

void *Heap_Alloc(s32 size, s16 alignment) {
    InputHeapBlock *best_blk;
    InputHeapBlock *cur_blk;
    void *result = NULL;
    u32 aligned_size;

    if (size != 0) {
        Heap_Lock();
        cur_blk = Input_GetHeapHead();
        aligned_size = (u32)(size + 0xF) & ~0xFU;
        best_blk = NULL;
        while ((cur_blk->flags & 8U) == 0U) {
            if ((cur_blk->flags & 1U) != 0U && cur_blk->size >= aligned_size) {
                best_blk = cur_blk;
            }
            cur_blk = (OpaquePtr)((BytePtr)(cur_blk) + ((s32)cur_blk->size + 0x10));
        }
        if (best_blk != NULL) {
            u32 old_size = best_blk->size;

            result = best_blk + 1;
            best_blk->flags = 2;
            best_blk->tag = alignment;
            if (aligned_size != old_size) {
                u32 rem = old_size - aligned_size;
                if (rem >= 0x20U) {
                    InputHeapBlock *split_blk = (OpaquePtr)((BytePtr)(result) + ((s32)aligned_size));
                    split_blk->flags = 1;
                    split_blk->size = (best_blk->size - aligned_size) - 0x10U;
                    best_blk->size = aligned_size;
                }
            }
        }
        Heap_Unlock();
    }
    return result;
}

void Heap_Free(s32 ptr_addr) {
    InputHeapBlock *cur_blk;
    InputHeapBlock *prev_blk;
    void *target;

    if (ptr_addr == 0) {
        return;
    }
    target = (OpaquePtr)(uintptr_t)(u32)(ptr_addr - 0x10);
    cur_blk = Input_GetHeapHead();
    prev_blk = NULL;
    while ((cur_blk->flags & 8U) == 0U) {
        InputHeapBlock *next_blk = (OpaquePtr)((BytePtr)(cur_blk) + ((s32)cur_blk->size + 0x10));

        if ((cur_blk->flags & 2U) != 0U && target == cur_blk) {
            cur_blk->flags = 1;
            if ((next_blk->flags & 1U) != 0U) {
                cur_blk->size += 0x10U + next_blk->size;
            }
            if (prev_blk != NULL && (prev_blk->flags & 1U) != 0U) {
                prev_blk->size += 0x10U + cur_blk->size;
            }
            break;
        }
        prev_blk = cur_blk;
        cur_blk = next_blk;
    }
}

s32 Heap_GetLargestFreeBlock(void) {
    InputHeapBlock *cur_blk = Input_GetHeapHead();
    s32 total_used = 0;

    while ((cur_blk->flags & 8U) == 0U) {
        if ((cur_blk->flags & 2U) != 0U) {
            total_used += (s32)cur_blk->size;
        }
        cur_blk = (OpaquePtr)((BytePtr)(cur_blk) + ((s32)cur_blk->size + 0x10));
    }
    return total_used;
}

void Heap_InitArena(u16 *arena_base, s32 arena_size) {
    InputHeapBlock *first_blk = (OpaquePtr)(arena_base);
    InputHeapBlock *end_sentinel = (OpaquePtr)((BytePtr)(arena_base) + (arena_size - 0x10));

    Heap_InitMutex();
    first_blk->flags = 1;
    Input_SetHeapHead(first_blk);
    first_blk->tag = 0;
    first_blk->size = (u32)(arena_size - 0x20);
    end_sentinel->flags = 8;
    end_sentinel->tag = 0;
    end_sentinel->size = 0;
}
