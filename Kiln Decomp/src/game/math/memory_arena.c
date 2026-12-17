/* Modular unit math/memory_arena: Memory_InitArenaBounds, Memory_AllocFromArena, Memory_GetArenaFrontPtr and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void Memory_InitArenaBounds(s32 heap_start, s32 heap_end) {
    u32 aligned_end = ((u32)(heap_end + 0x3F)) & ~0x3FU;
    u32 aligned_start = ((u32)(heap_start + 0x3F)) & ~0x3FU;

    gMemory_AllocFromArena_State_3 = aligned_end;
    gMemory_AllocFromArena_State_2 = aligned_start;
    gMemory_InitArenaBounds_State = 0;
    gMemory_AllocFromArena_State_1 = 0;
    memset((OpaquePtr)(uintptr_t)(u32)(aligned_start), 0, aligned_end - aligned_start);
}

u32 Memory_AllocFromArena(s32 size, s32 from_front) {
    u32 alloc_addr;

    if ((from_front & 0xFF) != 0) {
        alloc_addr = gMemory_AllocFromArena_State_2;
        gMemory_AllocFromArena_State_2 = alloc_addr + (u32)size;
    } else {
        alloc_addr = gMemory_AllocFromArena_State_3 - (u32)size;
        gMemory_AllocFromArena_State_3 = alloc_addr;
    }
    gMemory_AllocFromArena_State_1 += size;
    return alloc_addr;
}

u32 Memory_GetArenaFrontPtr(void) {
    return gMemory_AllocFromArena_State_2;
}

void Memory_ResetPoolCounters(void) {
    TwineMemTagStat *tag_stats = MathUtil_GetMemTagStats();
    u32 idx;

    for (idx = 0U; idx < TWINE_NUM_MEM_TAGS; idx++) {
        tag_stats[idx].allocated_bytes = 0;
    }
    gMemory_GetStackTop_State = gMemory_AllocFromArena_State_3;
    gMemory_ResetPoolCounters_State = gMemory_AllocFromArena_State_2;
    gMemory_BeginDynamicHeap_State_3 = gMemory_AllocFromArena_State_2;
    memset((OpaquePtr)(uintptr_t)(u32)(gMemory_AllocFromArena_State_2), 0, gMemory_AllocFromArena_State_3 - gMemory_AllocFromArena_State_2);
}

void Memory_BeginDynamicHeap(s8 enable_flag) {
    if ((MathUtil_IsDynamicHeapActive() == 0) && (enable_flag == 1)) {
        u32 aligned_start = (gMemory_BeginDynamicHeap_State_3 + 7U) & ~7U;
        u32 aligned_end = gMemory_AllocFromArena_State_3 & ~7U;
        u32 heap_size = (aligned_end - aligned_start) & 0x7FFFFFFFU;
        TwineMemHeapBlock *root = (OpaquePtr)(uintptr_t)(u32)(aligned_start);

        gMemory_FreeTagged_State_2 = 0;
        MathUtil_SetAllocHeapHead(NULL);
        gMemory_GetStackTop_State = aligned_end;
        gMemory_BeginDynamicHeap_State_3 = aligned_start;
        MathUtil_SetFreeHeapHead(root);
        root->prev = NULL;
        root->next = NULL;
        root->size = heap_size;
        gMemory_FreeTagged_State_1 = (s32)heap_size;
    }

    MathUtil_SetDynamicHeapActive(enable_flag);
    gMemory_BeginDynamicHeap_State_1 = 0x9C3C00;
    gMemory_BeginDynamicHeap_State_2 = 0x9C3C00;
}

void Memory_CoalesceFreeBlock(void *prev_block, void *cur_block, void *next_block, void *freed_block) {
    s32 merged_any;

    (void)prev_block;
    (void)cur_block;
    (void)next_block;
    (void)freed_block;
    do {
        TwineMemHeapBlock *cur = MathUtil_GetFreeHeapHead();

        merged_any = 0;
        while (cur != NULL) {
            TwineMemHeapBlock *adjacent = MathUtil_GetHeapBlockEnd(cur);

            if (adjacent == cur->next) {
                TwineMemHeapBlock *after = adjacent->next;

                cur->size += adjacent->size;
                cur->next = after;
                if (after != NULL) {
                    after->prev = cur;
                }
                merged_any = 1;
            }
            cur = cur->next;
        }
    } while (merged_any != 0);
}

u32 Memory_GetStackTop(void) {
    if (MathUtil_IsDynamicHeapActive() == 0) {
        return gMemory_GetStackTop_State;
    }
    return 0U;
}

void Memory_SetStackTop(u32 new_top) {
    if (MathUtil_IsDynamicHeapActive() == 0) {
        u32 old_top = gMemory_GetStackTop_State;

        gMemory_GetStackTop_State = new_top;
        gMemory_SetStackTop_State -= (s32)(new_top - old_top);
    }
}

u32 Memory_GetArenaLowWater(void) {
    return gMemory_BeginDynamicHeap_State_3;
}

u32 Memory_AllocTagged(s32 size, s32 tag_id) {
    TwineMemTagStat *tag_stats = MathUtil_GetMemTagStats();

    if (MathUtil_IsDynamicHeapActive() == 0) {
        u32 align_mask = (u32)(tag_stats[tag_id].alignment - 1);

        if (tag_id == 0x2D) {
            u32 raw_top = gMemory_GetStackTop_State - (u32)size;
            u32 aligned_top = raw_top - (raw_top & align_mask);
            u32 delta = gMemory_GetStackTop_State - aligned_top;

            gMemory_GetStackTop_State = aligned_top;
            gMemory_SetStackTop_State += (s32)delta;
            return aligned_top;
        } else {
            u32 prev_low = gMemory_BeginDynamicHeap_State_3;
            u32 aligned = (prev_low + align_mask) & ~align_mask;
            u32 next_low = aligned + (u32)size;

            gMemory_BeginDynamicHeap_State_3 = next_low;
            tag_stats[tag_id].allocated_bytes += (s32)(next_low - prev_low);
            return aligned;
        }
    }

    if (size != 0) {
        TwineMemHeapBlock *free_blk = MathUtil_GetFreeHeapHead();
        u32 min_needed = (u32)size + 0x18U;

        while (free_blk != NULL) {
            u32 blk_size = free_blk->size;

            if (blk_size >= min_needed) {
                u32 blk_end = (u32)(uintptr_t)(free_blk) + blk_size;
                u32 align_pad = (blk_end - (u32)size) & (u32)(tag_stats[tag_id].alignment - 1);

                if (blk_size >= (min_needed + align_pad)) {
                    u32 payload_with_pad = (u32)size + align_pad;
                    u32 total_block_bytes = payload_with_pad + (u32)sizeof(TwineMemHeapBlock);
                    TwineMemHeapBlock *alloc_blk = MathUtil_AllocTailSubBlock(free_blk, total_block_bytes);
                    TwineMemHeapBlock *alloc_head = MathUtil_GetAllocHeapHead();

                    tag_stats[tag_id].allocated_bytes += (s32)total_block_bytes;
                    gMemory_FreeTagged_State_1 -= (s32)total_block_bytes;
                    gMemory_FreeTagged_State_2 += (s32)total_block_bytes;
                    free_blk->size -= total_block_bytes;

                    alloc_blk->prev = NULL;
                    alloc_blk->size = total_block_bytes;
                    alloc_blk->next = alloc_head;
                    if (alloc_head != NULL) {
                        alloc_head->prev = alloc_blk;
                    }
                    MathUtil_SetAllocHeapHead(alloc_blk);
                    return (u32)(uintptr_t)(MathUtil_GetHeapPayloadFromBlock(alloc_blk));
                }
            }
            free_blk = free_blk->next;
        }
    }
    return 0U;
}

void Memory_FreeTagged(void *ptr, s32 tag_id) {
    if ((MathUtil_IsDynamicHeapActive() != 0) && (ptr != NULL)) {
        TwineMemTagStat *tag_stats = MathUtil_GetMemTagStats();
        TwineMemHeapBlock *blk = MathUtil_GetHeapBlockFromPayload(ptr);
        TwineMemHeapBlock *prev_alloc = blk->prev;
        TwineMemHeapBlock *next_alloc = blk->next;
        TwineMemHeapBlock *cur_free;
        u32 blk_size = blk->size;

        tag_stats[tag_id].allocated_bytes -= (s32)blk_size;
        gMemory_FreeTagged_State_2 -= (s32)blk_size;
        gMemory_FreeTagged_State_1 += (s32)blk_size;

        if (next_alloc != NULL) {
            next_alloc->prev = prev_alloc;
        }
        if (prev_alloc != NULL) {
            prev_alloc->next = next_alloc;
        }
        if (blk == MathUtil_GetAllocHeapHead()) {
            MathUtil_SetAllocHeapHead(next_alloc);
        }

        blk->prev = NULL;
        blk->next = NULL;

        cur_free = MathUtil_GetFreeHeapHead();
        while (cur_free != NULL) {
            TwineMemHeapBlock *next_free = cur_free->next;

            if (next_free == NULL) {
                if ((u32)(uintptr_t)(cur_free) < (u32)(uintptr_t)(blk)) {
                    cur_free->next = blk;
                    blk->next = NULL;
                    blk->prev = cur_free;
                } else {
                    TwineMemHeapBlock *prev_free = cur_free->prev;

                    if (prev_free != NULL) {
                        prev_free->next = blk;
                    }
                    cur_free->prev = blk;
                    blk->next = cur_free;
                    blk->prev = prev_free;
                }
                break;
            }
            if (((u32)(uintptr_t)(cur_free) < (u32)(uintptr_t)(blk)) &&
                ((u32)(uintptr_t)(blk) < (u32)(uintptr_t)(next_free))) {
                cur_free->next = blk;
                blk->prev = cur_free;
                next_free->prev = blk;
                blk->next = next_free;
                break;
            }
            cur_free = next_free;
        }

        Memory_CoalesceFreeBlock(cur_free, cur_free != NULL ? cur_free->next : NULL, blk, ptr);
    }
}

void Memory_ResetDynamicHeap(void) {
    if (MathUtil_IsDynamicHeapActive() != 0) {
        TwineMemHeapBlock *free_blk = MathUtil_GetFreeHeapHead();
        TwineMemHeapBlock *alloc_blk = MathUtil_GetAllocHeapHead();
        u32 largest_free = 0U;

        while (free_blk != NULL) {
            if (largest_free < free_blk->size) {
                largest_free = free_blk->size;
            }
            free_blk = free_blk->next;
        }
        while (alloc_blk != NULL) {
            alloc_blk = alloc_blk->next;
        }
    }
}

s32 Memory_SumAllocatedBytes(s32 include_dynamic) {
    s32 total = 0;

    if ((include_dynamic & 0xFF) == 0) {
        TwineMemTagStat *tag_stats = MathUtil_GetMemTagStats();
        u32 idx;

        for (idx = 0U; idx < TWINE_NUM_MEM_TAGS; idx++) {
            total += tag_stats[idx].allocated_bytes;
        }
        Memory_ResetDynamicHeap();
    }
    return total;
}
